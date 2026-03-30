#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "httplib.h" // Нужен для постеров

#include <vector>
#include <string>
#include <algorithm>
#include <iostream>

#include "parser.hpp"
#include "models.hpp"
#include "csv_handler.hpp"
#include "tree.hpp"
#include "rabin_karp.hpp"
#include "binary_search.hpp"

struct AppState {
    std::vector<Movie> webResults;
    MediaParser parser;
    Movie* selected = nullptr;
    std::vector<Movie> localDb;
    bool dbLoaded = false;
    
    FilmTree filmTree;
    int currentSort = 0;
    
    char titleSearch[128] = "";
    char descSearch[128] = "";
    char binSearchVal[64] = "";
    std::vector<Movie*> searchResults;
    
    // Состояние для многоуровневого поиска
    bool showManualForm = false;
    bool wasNotFoundAnywhere = false;
    bool isDbSearchResult = false; // Флаг: результат из БД или из сети
    
    // Поля для ручного ввода (кроме названия)
    char m_desc[500] = "";
    char m_year[10] = "";
    char m_rating[10] = "";
    char m_genres[200] = "";
    char m_poster[200] = "";
    char m_link[200] = "";

    Movie* lastSelectedDb = nullptr;
    GLuint posterTexture = 0;
    int posterW = 0, posterH = 0;
};

// --- ФУНКЦИЯ ЗАГРУЗКИ ПОСТЕРА ---
GLuint LoadTextureFromWeb(const std::string& path, int& out_w, int& out_h) {
    if (path.empty()) return 0;
    
    std::string host = "image.tmdb.org";
    std::string endpoint = path;
    if (path.find("http") == 0) {
        size_t start = path.find(host);
        if (start != std::string::npos) endpoint = path.substr(start + host.length());
    }
    
    httplib::Client cli("https://" + host);
    auto res = cli.Get(endpoint.c_str());
    if (res && res->status == 200) {
        int channels;
        unsigned char* data = stbi_load_from_memory((const stbi_uc*)res->body.data(), (int)res->body.size(), &out_w, &out_h, &channels, 4);
        if (!data) return 0;
        
        GLuint tex;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, out_w, out_h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data);
        return tex;
    }
    return 0;
}

// --- УМНЫЙ ПЕРЕНОС ТЕКСТА ---
void TextWithColorsWrapped(const std::vector<std::pair<std::string, ImVec4>>& segments) {
    float wrap_width = ImGui::GetContentRegionAvail().x;
    float current_x = 0.0f;
    
    for (const auto& seg : segments) {
        ImGui::PushStyleColor(ImGuiCol_Text, seg.second);
        std::string word;
        for (size_t i = 0; i < seg.first.length(); i++) {
            char c = seg.first[i];
            word += c;
            // Проверяем пробел, перенос строки или конец сегмента
            if (c == ' ' || c == '\n' || i == seg.first.length() - 1) {
                float w = ImGui::CalcTextSize(word.c_str()).x;
                if (current_x + w > wrap_width && current_x > 0) {
                    ImGui::NewLine();
                    current_x = 0.0f;
                }
                ImGui::TextUnformatted(word.c_str());
                ImGui::SameLine(0, 0);
                current_x += w;
                word.clear();
                if (c == '\n') {
                    ImGui::NewLine();
                    current_x = 0.0f;
                }
            }
        }
        ImGui::PopStyleColor();
    }
    ImGui::NewLine();
}

void RenderHighlightedDescription(const std::string& text, const std::string& query) {
    if (query.empty()) { 
        ImGui::TextWrapped("%s", text.c_str()); 
        return; 
    }
    
    std::string textLower = text;
    std::string queryLower = query;
    std::transform(textLower.begin(), textLower.end(), textLower.begin(), ::tolower);
    std::transform(queryLower.begin(), queryLower.end(), queryLower.begin(), ::tolower);

    auto positions = RabinKarp::Search(textLower, queryLower);
    if (positions.empty()) { 
        ImGui::TextWrapped("%s", text.c_str()); 
        return; 
    }

    std::vector<std::pair<std::string, ImVec4>> segments;
    size_t queryLen = query.length(); 
    size_t lastPos = 0;
    
    ImVec4 normalCol = ImGui::GetStyleColorVec4(ImGuiCol_Text);
    ImVec4 highlightCol = ImVec4(1.0f, 1.0f, 0.0f, 1.0f);

    for (size_t p : positions) {
        if (p > lastPos) segments.push_back({text.substr(lastPos, p - lastPos), normalCol});
        segments.push_back({text.substr(p, queryLen), highlightCol});
        lastPos = p + queryLen;
    }
    if (lastPos < text.length()) segments.push_back({text.substr(lastPos), normalCol});

    TextWithColorsWrapped(segments);
}

void RenderUI(AppState& state) {
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("FilmLibrary Pro", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);

    if (ImGui::BeginTabItem(u8"🔍 Поиск и Добавление")) {
    ImGui::InputText(u8"Название для поиска", state.titleSearch, sizeof(state.titleSearch));
    
    if (ImGui::Button(u8"Найти", ImVec2(120, 0))) {
        // Сброс старых состояний
        state.searchResults.clear();
        state.webResults.clear();
        state.selected = nullptr;
        state.showManualForm = false;
        state.wasNotFoundAnywhere = false;

        // 1. Поиск в локальной БД (Бинарный)
        state.searchResults = BinarySearch::ByTitle(state.localDb, state.titleSearch);
        
        if (!state.searchResults.empty()) {
            state.isDbSearchResult = true;
        } else {
            // 2. Если в БД нет, парсим TMDB
            state.webResults = state.parser.SearchMovies(state.titleSearch);
            state.isDbSearchResult = false;
            
            if (state.webResults.empty()) {
                // 3. Если и там нет, предлагаем ручной ввод
                state.wasNotFoundAnywhere = true;
                state.showManualForm = true;
            }
        }
    }

    ImGui::Separator();

    // Отображение результатов
    if (state.isDbSearchResult && !state.searchResults.empty()) {
        ImGui::TextColored(ImVec4(0, 1, 0, 1), u8"Найдено в локальной базе:");
        for (auto* m : state.searchResults) {
            if (ImGui::Selectable(m->title.c_str(), state.selected == m)) state.selected = m;
        }
    } 
    else if (!state.webResults.empty()) {
        ImGui::TextColored(ImVec4(0, 0.7f, 1, 1), u8"Найдено в TMDB (нажмите, чтобы добавить):");
        for (auto& m : state.webResults) {
            if (ImGui::Selectable(m.title.c_str(), false)) {
                // Логика добавления в БД
                state.localDb.push_back(m);
                state.filmTree.BuildFromMovies(state.localDb, (TreeSortField)state.currentSort);
                CsvHandler::Save("data/movies.csv", state.localDb);
                ImGui::OpenPopup(u8"Добавлено");
            }
        }
    }

    // Форма ручного ввода
    if (state.showManualForm) {
        ImGui::TextColored(ImVec4(1, 0, 0, 1), u8"Фильм не найден. Введите данные вручную:");
        ImGui::Text(u8"Название: %s", state.titleSearch); // Название берется из поиска
        ImGui::InputText(u8"Год", state.m_year, 10);
        ImGui::InputText(u8"Рейтинг", state.m_rating, 10);
        ImGui::InputText(u8"Описание", state.m_desc, 500);
        ImGui::InputText(u8"Ссылка TMDB", state.m_link, 200);
        
        if (ImGui::Button(u8"Сохранить в базу")) {
            Movie nm;
            nm.id = (state.localDb.empty()) ? 1 : state.localDb.back().id + 1;
            nm.title = state.titleSearch;
            nm.year = atoi(state.m_year);
            nm.rating = (float)atof(state.m_rating);
            nm.description = state.m_desc;
            nm.streamLink = state.m_link;
            
            state.localDb.push_back(nm);
            CsvHandler::Save("data/movies.csv", state.localDb);
            state.filmTree.BuildFromMovies(state.localDb, (TreeSortField)state.currentSort);
            state.showManualForm = false;
        }
    }
    ImGui::EndTabItem();
}

        // --- Вкладка Базы ---
        if (ImGui::BeginTabItem(u8"📁 База")) {
            ImGui::BeginChild("SidePanel", ImVec2(350, 0), true);
            
            const char* sortItems[] = { "ID", u8"Название", u8"Год", u8"Рейтинг" };
            if (ImGui::Combo(u8"Сортировка дерева", &state.currentSort, sortItems, 4)) {
                state.filmTree.BuildFromMovies(state.localDb, (TreeSortField)state.currentSort);
                state.searchResults.clear();
            }
            
            ImGui::Separator();
            ImGui::InputText("##rk", state.descSearch, sizeof(state.descSearch));
            if (ImGui::Button(u8"RK Поиск (Текст)", ImVec2(-1, 0))) {
                state.searchResults = RabinKarp::SearchInDescription(state.localDb, state.descSearch);
            }

            ImGui::Separator();
            ImGui::InputText("##bin", state.binSearchVal, sizeof(state.binSearchVal));
            if (ImGui::Button(u8"По названию", ImVec2(105, 0))) state.searchResults = BinarySearch::ByTitle(state.localDb, state.binSearchVal);
            ImGui::SameLine();
            if (ImGui::Button(u8"По году", ImVec2(105, 0))) state.searchResults = BinarySearch::ByYear(state.localDb, atoi(state.binSearchVal));
            ImGui::SameLine();
            if (ImGui::Button(u8"По жанру", ImVec2(105, 0))) state.searchResults = BinarySearch::ByGenre(state.localDb, state.binSearchVal);

            if (ImGui::Button(u8"Сбросить фильтры", ImVec2(-1, 30))) state.searchResults.clear();

            ImGui::Separator();
            ImGui::BeginChild("ListItems", ImVec2(0, -1), false);
            // В блоке вкладки "📁 База"
auto items = (strlen(state.binSearchVal) > 0 || !state.searchResults.empty()) 
             ? state.searchResults 
             : state.filmTree.InOrderTraversal();

// Если поиск был активен, но ничего не найдено — не показываем ничего, вместо всех фильмов
if (strlen(state.binSearchVal) > 0 && state.searchResults.empty()) {
    ImGui::Text(u8"Ничего не найдено");
} else {
    for (auto* m : items) {
        if (ImGui::Selectable(m->title.c_str(), state.selected == m)) state.selected = m;
    }
}
            ImGui::EndChild();
            ImGui::EndChild();

            ImGui::SameLine();

            // --- Правая Панель (Детали) ---
            ImGui::BeginChild("DetailPanel", ImVec2(0, 0), false);
if (state.selected) {
    ImGui::Columns(2, "detailCols", false);
    ImGui::SetColumnWidth(0, 220);
    
    // --- ЗАГРУЗКА И РЕНДЕР ПОСТЕРА ---
    if (state.selected != state.lastSelectedDb) {
        if (state.posterTexture != 0) glDeleteTextures(1, &state.posterTexture);
        state.posterTexture = LoadTextureFromWeb(state.selected->posterUrl, state.posterW, state.posterH);
        state.lastSelectedDb = state.selected;
    }

    if (state.posterTexture != 0) {
        ImGui::Image((void*)(intptr_t)state.posterTexture, ImVec2(200, 300));
    } else {
        ImGui::Button(u8"Нет обложки", ImVec2(200, 300));
    }
    
    ImGui::NextColumn();

    // --- ИНФОРМАЦИЯ О ФИЛЬМЕ ---
    ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), u8"%s", state.selected->title.c_str());
    
    // ТРЕБОВАНИЕ: Отображение ID в нашей базе данных
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "ID в базе: %d", state.selected->id);
    
    ImGui::Separator();
    
    ImGui::Text(u8"Год: %d | Рейтинг: %.1f", state.selected->year, state.selected->rating);
    
    // ТРЕБОВАНИЕ: ОБЯЗАТЕЛЬНО должна быть ссылка на фильм (tmdb)
    ImGui::Text(u8"Ссылка TMDB:"); 
    ImGui::SameLine();
    if (!state.selected->streamLink.empty()) {
        ImGui::TextColored(ImVec4(0.2f, 0.7f, 1.0f, 1.0f), "%s", state.selected->streamLink.c_str());
        if (ImGui::IsItemClicked()) {
            // Здесь можно добавить логику открытия ссылки в браузере
        }
    } else {
        ImGui::TextDisabled(u8"отсутствует");
    }

    ImGui::Spacing();
    ImGui::Text(u8"Жанры:"); 
    ImGui::SameLine();
    if (state.selected->genres.empty()) {
        ImGui::TextDisabled(u8"не указаны");
    } else {
        for(auto& g : state.selected->genres) { 
            ImGui::Text("[%s]", g.c_str()); 
            ImGui::SameLine(); 
        }
    }
    ImGui::NewLine();
    
    ImGui::Separator();
    ImGui::Text(u8"Описание:");
    RenderHighlightedDescription(state.selected->description, state.descSearch);
    
    ImGui::Columns(1);
} else {
    // Состояние, когда фильм не выбран
    ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth()/2 - 50, ImGui::GetWindowHeight()/2));
    ImGui::TextDisabled(u8"Выберите фильм из списка...");
}

        ImGui::EndTabBar();
    }
    ImGui::End();
}

int main(int argc, char** argv) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) return -1;
    SDL_Window* window = SDL_CreateWindow("FilmLib Pro 2026", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_context);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->AddFontFromFileTTF("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 18.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic());

    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 130");

    AppState state;
    state.localDb = CsvHandler::Load("data/movies.csv");
    if (!state.localDb.empty()) {
        state.filmTree.BuildFromMovies(state.localDb, TreeSortField::ById);
        state.dbLoaded = true;
    }

    bool done = false;
    while (!done) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT) done = true;
        }
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        RenderUI(state);

        ImGui::Render();
        glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
        glClearColor(0.15f, 0.15f, 0.18f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }
    
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
