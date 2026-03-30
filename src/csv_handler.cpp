#include "csv_handler.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
std::string CsvHandler::ToLower(const std::string& s) {
    std::string r = s;
    for (auto& c : r) {
        if (static_cast<unsigned char>(c) < 128) // Только ASCII
            c = std::tolower(static_cast<unsigned char>(c));
    }
    return r;
}

std::string CsvHandler::Escape(const std::string& s) {
    if (s.find_first_of(",\"\n") != std::string::npos) {
        std::string r = "\"";
        for (char c : s) { if (c == '"') r += "\"\""; else r += c; }
        return r + "\"";
    }
    return s;
}

// НОВЫЙ метод Split, который умеет игнорировать запятые внутри кавычек
std::vector<std::string> CsvHandler::Split(const std::string& s, char delim) {
    std::vector<std::string> out;
    std::string current;
    bool inQuotes = false;
    for (size_t i = 0; i < s.length(); ++i) {
        char c = s[i];
        if (c == '"') {
            if (inQuotes && i + 1 < s.length() && s[i+1] == '"') {
                current += '"'; // Обработка экранированной кавычки ""
                i++;
            } else {
                inQuotes = !inQuotes; // Переключение состояния кавычек
            }
        } else if (c == delim && !inQuotes) {
            out.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }
    out.push_back(current);
    return out;
}

std::vector<Movie> CsvHandler::Load(const std::string& path) {
    std::vector<Movie> res;
    std::ifstream f(path); 
    if (!f.is_open()) return res;

    std::string line; 
    if (!std::getline(f, line)) return res;

    while (std::getline(f, line)) {
        // Убиваем \r в конце строки, чтобы не ломались ссылки на картинки
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        
        auto p = Split(line, ',');
        if (p.size() < 8) continue;

        try {
            Movie m;
            m.id = p[0].empty() ? 0 : std::stoi(p[0]); 
            m.title = p[1];
            m.description = p[2];
            m.year = p[3].empty() ? 0 : std::stoi(p[3]); 
            m.rating = p[4].empty() ? 0.0 : std::stod(p[4]);
            
            auto gs = Split(p[5], '|');
            for (const auto& g : gs) if (!g.empty()) m.genres.push_back(g);
            
            auto cs = Split(p[6], '|');
            for (const auto& c : cs) {
                auto ac = Split(c, ':');
                if (ac.size() >= 2) m.cast.push_back({0, ac[0], ac[1]});
            }
            m.streamLink = p[7];
            if (p.size() >= 9) m.posterUrl = p[8]; // Теперь без \r!
            
            res.push_back(m);
        } catch (...) { continue; } 
    }
    return res;
}

bool CsvHandler::Save(const std::string& path, const std::vector<Movie>& movies) {
    std::ofstream f(path);
    if (!f) return false;
    f << "id,title,description,year,rating,genres,cast,streamLink\n";
    for (const auto& m : movies) {
        auto join = [](const std::vector<std::string>& v, char sep) {
            std::string r; for (size_t i=0;i<v.size();++i) { if(i) r+=sep; r+=v[i]; } return r;
        };
        f << m.id << "," << Escape(m.title) << "," << Escape(m.description) << ","
  << m.year << "," << m.rating << ","
  << Escape(join(m.genres, '|')) << ","
  << Escape(join([&](){ std::vector<std::string> r; for(const auto&c:m.cast) r.push_back(c.name+":"+c.character); return r;}(), '|')) << ","
  << Escape(m.streamLink) << "," 
  << Escape(m.posterUrl) << "\n"; // Добавили запись posterUrl
    }
    return true;
}

Movie* CsvHandler::FindByTitle(std::vector<Movie>& movies, const std::string& title) {
    std::string query = ToLower(title);
    for (auto& m : movies) {
        if (ToLower(m.title) == query) return &m;
    }
    return nullptr;
}
