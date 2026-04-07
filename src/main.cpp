#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "httplib.h"

#include <vector>
#include <string>
#include <algorithm>
#include <iostream>
#include <cstring>
#include <cctype>
#include <cstdlib>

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

    bool showManualForm = false;
    bool wasNotFoundAnywhere = false;
    bool isDbSearchResult = false;

    char m_desc[500] = "";
    char m_year[10] = "";
    char m_rating[10] = "";
    char m_genres[200] = "";
    char m_poster[200] = "";
    char m_link[200] = "";

    Movie* lastSelectedDb = nullptr;
    GLuint posterTexture = 0;
    int posterW = 0, posterH = 0;
    bool sortAscending = true;
};

GLuint LoadTextureFromWeb(const std::string& path, int& out_w, int& out_h) {
    if (path.empty()) return 0;

    std::string host;
    std::string endpoint;

    if (path[0] == '/') {
        host = "image.tmdb.org";
        endpoint = "/t/p/w500" + path;
    }
    else if (path.find("http") == 0) {
        size_t host_start = path.find("://") + 3;
        size_t path_start = path.find('/', host_start);

        host = path.substr(host_start, path_start - host_start);
        endpoint = path.substr(path_start);
    }
    else {
        return 0;
    }

    httplib::Client cli("https://" + host);
    auto res = cli.Get(endpoint.c_str());
    if (res && res->status == 200) {
        int channels;
        unsigned char* data = stbi_load_from_memory(
            (const stbi_uc*)res->body.data(),
            (int)res->body.size(),
            &out_w,
            &out_h,
            &channels,
            4
        );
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

static std::string TrimCopy(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

static std::string ToLowerCopy(const std::string& s) {
    std::string r = s;
    std::transform(r.begin(), r.end(), r.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return r;
}

static std::string NormalizeTitle(const std::string& s) {
    return ToLowerCopy(TrimCopy(s));
}

static bool StartsWithIgnoreCase(const std::string& text, const std::string& prefix) {
    std::string t = NormalizeTitle(text);
    std::string p = NormalizeTitle(prefix);
    if (p.empty()) return true;
    if (t.size() < p.size()) return false;
    return std::equal(p.begin(), p.end(), t.begin());
}

static std::vector<std::string> SplitGenres(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == ',' || c == ';') {
            std::string t = TrimCopy(cur);
            if (!t.empty()) out.push_back(t);
            cur.clear();
        } else {
            cur += c;
        }
    }
    std::string t = TrimCopy(cur);
    if (!t.empty()) out.push_back(t);
    return out;
}

static int GetNextDbId(const std::vector<Movie>& db) {
    int mx = 0;
    for (const auto& m : db) mx = std::max(mx, m.id);
    return mx + 1;
}

static Movie* FindExistingMovieByTitleYear(std::vector<Movie>& db, const Movie& candidate) {
    const std::string ct = NormalizeTitle(candidate.title);
    for (auto& m : db) {
        if (NormalizeTitle(m.title) == ct && m.year == candidate.year) {
            return &m;
        }
    }
    return nullptr;
}

static std::vector<Movie*> BinarySearchMoviesByTitleAll(std::vector<Movie>& db, const std::string& query) {
    std::vector<Movie*> result;
    std::string q = TrimCopy(query);
    if (q.empty()) return result;

    std::vector<Movie*> sorted;
    sorted.reserve(db.size());
    for (auto& m : db) sorted.push_back(&m);

    std::sort(sorted.begin(), sorted.end(), [](const Movie* a, const Movie* b) {
        return NormalizeTitle(a->title) < NormalizeTitle(b->title);
    });

    const std::string qn = NormalizeTitle(q);

    auto it = std::lower_bound(sorted.begin(), sorted.end(), qn,
        [](const Movie* m, const std::string& value) {
            return NormalizeTitle(m->title) < value;
        });

    for (; it != sorted.end(); ++it) {
        if (StartsWithIgnoreCase((*it)->title, q)) {
            result.push_back(*it);
        } else {
            break;
        }
    }

    return result;
}

static void OpenUrl(const std::string& url) {
    if (!url.empty()) {
        SDL_OpenURL(url.c_str());
    }
}

static void ClearTitleSearchState(AppState& state) {
    state.searchResults.clear();
    state.webResults.clear();
    state.showManualForm = false;
    state.wasNotFoundAnywhere = false;
    state.isDbSearchResult = false;
    state.selected = nullptr;

    if (state.posterTexture != 0) {
        glDeleteTextures(1, &state.posterTexture);
        state.posterTexture = 0;
    }
    state.posterW = 0;
    state.posterH = 0;
    state.lastSelectedDb = nullptr;
}

static void ClearManualFields(AppState& state) {
    std::memset(state.m_desc, 0, sizeof(state.m_desc));
    std::memset(state.m_year, 0, sizeof(state.m_year));
    std::memset(state.m_rating, 0, sizeof(state.m_rating));
    std::memset(state.m_genres, 0, sizeof(state.m_genres));
    std::memset(state.m_poster, 0, sizeof(state.m_poster));
    std::memset(state.m_link, 0, sizeof(state.m_link));
}

static void SelectLocalMovie(AppState& state, Movie* m) {
    state.selected = m;
    state.lastSelectedDb = nullptr;
}

static void TextWithColorsWrapped(const std::vector<std::pair<std::string, ImVec4>>& segments) {
    float wrap_width = ImGui::GetContentRegionAvail().x;
    float current_x = 0.0f;

    for (const auto& seg : segments) {
        ImGui::PushStyleColor(ImGuiCol_Text, seg.second);
        std::string word;
        for (size_t i = 0; i < seg.first.length(); i++) {
            char c = seg.first[i];
            word += c;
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

static void RenderHighlightedDescription(const std::string& text, const std::string& query) {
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

static bool PointerInLocalDb(AppState& state, Movie* ptr) {
    for (auto& m : state.localDb) {
        if (&m == ptr) return true;
    }
    return false;
}

static void DrawTmdbLink(const std::string& url) {
    if (url.empty()) {
        ImGui::TextDisabled(u8"нет ссылки");
        return;
    }

    ImGui::TextWrapped("%s", url.c_str());
    if (ImGui::Button(u8"Открыть TMDB")) {
        OpenUrl(url);
    }
    ImGui::SameLine();
    if (ImGui::Button(u8"Копировать ссылку")) {
        SDL_SetClipboardText(url.c_str());
    }
}

static void RenderManualForm(AppState& state) {
    ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.2f, 1.0f), u8"Ничего не найдено. Добавление вручную");
    ImGui::Separator();

    ImGui::Text(u8"Название берется из поля поиска:");
    ImGui::BeginDisabled();
    ImGui::InputText("##manual_title", state.titleSearch, sizeof(state.titleSearch));
    ImGui::EndDisabled();

    ImGui::InputText(u8"Год", state.m_year, sizeof(state.m_year));
    ImGui::InputText(u8"Рейтинг", state.m_rating, sizeof(state.m_rating));
    ImGui::InputText(u8"Жанры через запятую", state.m_genres, sizeof(state.m_genres));
    ImGui::InputText(u8"Постер / URL", state.m_poster, sizeof(state.m_poster));
    ImGui::InputText(u8"TMDB ссылка (обязательно)", state.m_link, sizeof(state.m_link));
    ImGui::InputTextMultiline(u8"Описание", state.m_desc, sizeof(state.m_desc), ImVec2(-1, 120));

    const bool canSave = std::strlen(state.m_link) > 0;

    if (!canSave) {
        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), u8"TMDB ссылка обязательна.");
    }

    if (ImGui::Button(u8"Сохранить в базу", ImVec2(-1, 0))) {
        if (canSave) {
            Movie nm;
            nm.id = GetNextDbId(state.localDb);
            nm.title = TrimCopy(state.titleSearch);
            nm.year = std::atoi(state.m_year);
            nm.rating = static_cast<float>(std::atof(state.m_rating));
            nm.description = state.m_desc;
            nm.posterUrl = state.m_poster;
            nm.streamLink = state.m_link;
            nm.genres = SplitGenres(state.m_genres);

            state.localDb.push_back(nm);
            CsvHandler::Save("data/movies.csv", state.localDb);
            state.filmTree.BuildFromMovies(state.localDb, (TreeSortField)state.currentSort);
            state.showManualForm = false;
            SelectLocalMovie(state, &state.localDb.back());
        }
    }
}

static void SearchByTitleAndFallback(AppState& state) {
    std::string query = TrimCopy(state.titleSearch);

    ClearTitleSearchState(state);
    ClearManualFields(state);

    if (query.empty()) {
        return;
    }

    std::strncpy(state.titleSearch, query.c_str(), sizeof(state.titleSearch) - 1);
    state.titleSearch[sizeof(state.titleSearch) - 1] = '\0';

    state.searchResults = BinarySearchMoviesByTitleAll(state.localDb, query);
    if (!state.searchResults.empty()) {
        state.isDbSearchResult = true;
        SelectLocalMovie(state, state.searchResults.front());
        return;
    }

    state.webResults = state.parser.SearchMovies(query);
    if (!state.webResults.empty()) {
        state.isDbSearchResult = false;
        state.selected = &state.webResults.front();
        state.wasNotFoundAnywhere = false;
        return;
    }

    state.wasNotFoundAnywhere = true;
    state.showManualForm = true;
}

void RenderUI(AppState& state) {
    static Movie tmdbPreviewMovie;
    static bool tmdbPreviewValid = false;

    auto setTmdbPreview = [&](const Movie& m) {
        tmdbPreviewMovie = m;
        tmdbPreviewValid = true;
        state.selected = &tmdbPreviewMovie;
        state.lastSelectedDb = nullptr;
    };

    auto addTmdbMovieToDb = [&](const Movie& m) {
        Movie nm = m;

        nm.id = state.localDb.empty() ? 1 : (state.localDb.back().id + 1);

        if (nm.streamLink.empty() || nm.streamLink == "N/A") {
            nm.streamLink = "https://www.themoviedb.org/search?query=" + nm.title;
        }

        state.localDb.push_back(nm);
        CsvHandler::Save("data/movies.csv", state.localDb);
        state.filmTree.BuildFromMovies(state.localDb, (TreeSortField)state.currentSort);

        state.selected = &state.localDb.back();
        state.lastSelectedDb = nullptr;
        tmdbPreviewValid = false;

        state.searchResults = BinarySearchMoviesByTitleAll(state.localDb, state.titleSearch);
        state.webResults.clear();
    };

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("Cinemateca", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);

    if (ImGui::BeginTabBar("MainTabs")) {

        if (ImGui::BeginTabItem(u8"Поиск и Добавление")) {
            ImGui::InputText(u8"Название для поиска", state.titleSearch, sizeof(state.titleSearch));

            if (ImGui::Button(u8"Найти", ImVec2(120, 0)) ||
                ImGui::IsItemDeactivatedAfterEdit()) {
                SearchByTitleAndFallback(state);
            }

            ImGui::Separator();

            if (!state.searchResults.empty()) {
                ImGui::TextColored(ImVec4(0, 1, 0, 1), u8"Найдено в локальной базе:");
                ImGui::Separator();

                for (auto* m : state.searchResults) {
                    std::string label = "[" + std::to_string(m->id) + "] " + m->title + " (" + std::to_string(m->year) + ")";
                    if (ImGui::Selectable(label.c_str(), state.selected == m)) {
                        SelectLocalMovie(state, m);
                    }
                }
            } else if (!state.webResults.empty()) {
                ImGui::TextColored(ImVec4(0, 0.7f, 1.0f, 1.0f), u8"Найдено в TMDB:");
                ImGui::Separator();

                bool added = false;

                for (size_t i = 0; i < state.webResults.size(); ++i) {
                    Movie& m = state.webResults[i];
                    ImGui::PushID((int)i);

                    std::string label = "[TMDB] " + m.title + " (" + std::to_string(m.year) + ")";
                    bool isSelected = tmdbPreviewValid &&
                                      state.selected == &tmdbPreviewMovie &&
                                      tmdbPreviewMovie.title == m.title &&
                                      tmdbPreviewMovie.year == m.year;

                    if (ImGui::Selectable(label.c_str(), isSelected)) {
                        setTmdbPreview(m);
                    }

                    ImGui::BeginGroup();

                    if (ImGui::Button("Preview")) {
                        setTmdbPreview(m);
                    }

                    ImGui::SameLine();
                    if (ImGui::Button(u8"Добавить")) {
                        addTmdbMovieToDb(m);
                        added = true;
                    }

                    ImGui::SameLine();
                    if (ImGui::Button("Link")) {
                        std::string url = m.streamLink;
                        if (url.empty() || url == "N/A") {
                            url = "https://www.themoviedb.org/search?query=" + m.title;
                        }
                        OpenUrl(url);
                    }

                    ImGui::EndGroup();
                    ImGui::Separator();
                    ImGui::PopID();

                    if (added) {
                        break;
                    }
                }
            } else if (state.showManualForm) {
                RenderManualForm(state);
            } else {
                ImGui::TextDisabled(u8"Введите название и нажмите \"Найти\"");
            }

            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem(u8"База")) {
            ImGui::BeginChild("SidePanel", ImVec2(400, 0), true);

            const char* sortItems[] = { "ID", u8"Название", u8"Год", u8"Рейтинг" };
            ImGui::PushItemWidth(250);
            if (ImGui::Combo(u8"Сортировка", &state.currentSort, sortItems, 4)) {
                state.filmTree.BuildFromMovies(state.localDb, (TreeSortField)state.currentSort);
                state.searchResults.clear();
            }
            ImGui::SameLine();
// Кнопка-стрелка, меняющая направление
	const char* arrowLabel = state.sortAscending ? "##up" : "##down";
	if (ImGui::ArrowButton(arrowLabel, state.sortAscending ? ImGuiDir_Up : ImGuiDir_Down)) {
    		state.sortAscending = !state.sortAscending;
	}
	if (ImGui::IsItemHovered()) ImGui::SetTooltip(state.sortAscending ? u8"По возрастанию" : u8"По убыванию");

            ImGui::Separator();
            ImGui::InputText("##rk", state.descSearch, sizeof(state.descSearch));
            if (ImGui::Button(u8"RK Поиск (Текст)", ImVec2(-1, 0))) {
                state.searchResults = RabinKarp::SearchInDescription(state.localDb, state.descSearch);
            }

            ImGui::Separator();
            ImGui::InputText("##bin", state.binSearchVal, sizeof(state.binSearchVal));
            if (ImGui::Button(u8"По названию", ImVec2(105, 0))) {
                state.searchResults = BinarySearchMoviesByTitleAll(state.localDb, state.binSearchVal);
            }
            ImGui::SameLine();
            if (ImGui::Button(u8"По году", ImVec2(105, 0))) {
                state.searchResults = BinarySearch::ByYear(state.localDb, std::atoi(state.binSearchVal));
            }
            ImGui::SameLine();
            if (ImGui::Button(u8"По жанру", ImVec2(105, 0))) {
                state.searchResults = BinarySearch::ByGenre(state.localDb, state.binSearchVal);
            }

            if (ImGui::Button(u8"Сбросить фильтры", ImVec2(-1, 30))) {
                state.searchResults.clear();
                std::memset(state.binSearchVal, 0, sizeof(state.binSearchVal));
                std::memset(state.descSearch, 0, sizeof(state.descSearch));
            }

            ImGui::Separator();
            ImGui::BeginChild("ListItems", ImVec2(0, -1), false);

            const bool titleFilterActive = std::strlen(state.binSearchVal) > 0;
            const bool descFilterActive = std::strlen(state.descSearch) > 0;

            if (titleFilterActive || descFilterActive) {
                if (state.searchResults.empty()) {
                    ImGui::TextDisabled(u8"Ничего не найдено");
                } else {
                    for (auto* m : state.searchResults) {
                        std::string label = "[" + std::to_string(m->id) + "] " + m->title + " (" + std::to_string(m->year) + ")";
                        if (ImGui::Selectable(label.c_str(), state.selected == m)) {
                            SelectLocalMovie(state, m);
                        }
                    }
                }
            } else {
                auto items = state.filmTree.InOrderTraversal(state.sortAscending);
                for (auto* m : items) {
                    std::string label = "[" + std::to_string(m->id) + "] " + m->title + " (" + std::to_string(m->year) + ")";
                    if (ImGui::Selectable(label.c_str(), state.selected == m)) {
                        SelectLocalMovie(state, m);
                    }
                }
            }

            ImGui::EndChild();
            ImGui::EndChild();

            ImGui::SameLine();

            ImGui::BeginChild("DetailPanel", ImVec2(0, 0), false);

            if (state.selected) {
                if (state.selected != state.lastSelectedDb) {
                    if (state.posterTexture != 0) {
                        glDeleteTextures(1, &state.posterTexture);
                        state.posterTexture = 0;
                    }

                    const std::string& posterSrc =
                        state.selected->posterUrl.empty() ? state.selected->streamLink : state.selected->posterUrl;

                    state.posterTexture = LoadTextureFromWeb(posterSrc, state.posterW, state.posterH);
                    state.lastSelectedDb = state.selected;
                }

                ImGui::Columns(2, "detailCols", false);
                ImGui::SetColumnWidth(0, 220);

                if (state.posterTexture != 0) {
                    ImGui::Image((void*)(intptr_t)state.posterTexture, ImVec2(200, 300));
                } else {
                    ImGui::Button(u8"Нет обложки", ImVec2(200, 300));
                }

                ImGui::NextColumn();

                ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), "%s", state.selected->title.c_str());

                if (PointerInLocalDb(state, state.selected)) {
                    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "ID в базе: %d", state.selected->id);
                } else {
                    ImGui::TextColored(ImVec4(0.4f, 0.6f, 1.0f, 1.0f), u8"TMDB preview, в базе ещё нет ID");
                }

                ImGui::Separator();
                ImGui::Text(u8"Год: %d | Рейтинг: %.1f", state.selected->year, state.selected->rating);

                ImGui::Separator();
                ImGui::Text(u8"Ссылка TMDB:");
                DrawTmdbLink(state.selected->streamLink);

                ImGui::Spacing();
                ImGui::Text(u8"Жанры:");
                if (state.selected->genres.empty()) {
                    ImGui::TextDisabled(u8"не указаны");
                } else {
                    for (auto& g : state.selected->genres) {
                        ImGui::SameLine();
                        ImGui::Text("[%s]", g.c_str());
                    }
                }

                // === НОВОЕ: ОТОБРАЖЕНИЕ АКТЕРОВ ===
                ImGui::Separator();
                ImGui::Text(u8"Актеры:");
                if (state.selected->cast.empty()) {
                    ImGui::TextDisabled(u8"не указаны");
                } else {
                    ImGui::BeginChild("ActorsList", ImVec2(0, 120), true);
                    for (size_t i = 0; i < state.selected->cast.size(); ++i) {
                        const auto& actor = state.selected->cast[i];
                        ImGui::Text("%s", actor.name.c_str());
                        if (!actor.character.empty()) {
                            ImGui::SameLine();
                            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "— %s", actor.character.c_str());
                        }
                        if (i < state.selected->cast.size() - 1) {
                            ImGui::Separator();
                        }
                    }
                    ImGui::EndChild();
                }
                // ===================================

                ImGui::Separator();
                ImGui::Text(u8"Описание:");
                RenderHighlightedDescription(state.selected->description, state.descSearch);

                ImGui::Columns(1);
            } else {
                ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth() / 2 - 80, ImGui::GetWindowHeight() / 2));
                ImGui::TextDisabled(u8"Выберите фильм из списка...");
            }

            ImGui::EndChild();
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    ImGui::End();
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    std::cout << "\n\n";
    std::cout << "########################################################\n";
    std::cout << "#  ЗАПУСК ТЕСТИРОВАНИЯ АЛГОРИТМОВ                     #\n";
    std::cout << "########################################################\n\n";
    
    BinarySearch::RunBenchmark();
    FilmTree::RunBenchmark();
    RabinKarp::RunBenchmark();
    
    std::cout << "########################################################\n";
    std::cout << "#  ТЕСТИРОВАНИЕ ЗАВЕРШЕНО — ЗАПУСК GUI                #\n";
    std::cout << "########################################################\n\n";

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) return -1;

    SDL_Window* window = SDL_CreateWindow(
        "Cinemateca",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 720,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
    );

    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_context);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->AddFontFromFileTTF(
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        18.0f,
        nullptr,
        io.Fonts->GetGlyphRangesCyrillic()
    );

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
