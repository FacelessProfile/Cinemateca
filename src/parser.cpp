#include "parser.hpp"

MediaParser::MediaParser() : client("https://api.themoviedb.org") {
    client.set_follow_location(true);
}

Movie MediaParser::parseJsonToMovie(const nlohmann::json& j) {
    Movie m;
    
    // Лямбда для безопасного получения строк (обрабатывает null)
    auto safeString = [](const nlohmann::json& json, const std::string& key, const std::string& def) {
        return (json.contains(key) && json[key].is_string()) ? json[key].get<std::string>() : def;
    };

    m.id = j.value("id", 0);
    
    // Используем safeString для всех потенциально null-полей
    m.title = safeString(j, "title", safeString(j, "name", "Unknown")); 
    m.description = safeString(j, "overview", "No description available.");

    std::string date = safeString(j, "release_date", "");
    m.year = 0;
    if (date.length() >= 4) {
        try {
            m.year = std::stoi(date.substr(0, 4));
        } catch (...) { m.year = 0; }
    }

    m.rating = j.value("vote_average", 0.0);
    m.streamLink = "https://www.themoviedb.org/movie/" + std::to_string(m.id);
    
    m.posterUrl = safeString(j, "poster_path", "");
    if (!m.posterUrl.empty()) {
        m.posterUrl = "https://image.tmdb.org/t/p/w300" + m.posterUrl; 
    }

    // В блоке с актерами тоже нужно поправить:
    httplib::Client c("https://api.themoviedb.org"); 
    std::string creditsPath = "/3/movie/" + std::to_string(m.id) + "/credits?api_key=" + apiKey;
    auto res = c.Get(creditsPath.c_str());
    
    if (res && res->status == 200) {
        auto castJ = nlohmann::json::parse(res->body);
        if (castJ.contains("cast") && castJ["cast"].is_array()) {
            for (auto& item : castJ["cast"]) {
                m.cast.push_back({
                    item.value("id", 0),
                    safeString(item, "name", ""),      // Защита тут
                    safeString(item, "character", "") // И тут
                });
                if (m.cast.size() >= 5) break; 
            }
        }
    }
    return m;
}

std::vector<Movie> MediaParser::SearchMovies(std::string query) {
    std::vector<Movie> results;
    if (query.empty()) return results;

    // Кодируем пробелы
    std::string query_encoded = query;
    size_t pos = 0;
    while((pos = query_encoded.find(' ', pos)) != std::string::npos) {
         query_encoded.replace(pos, 1, "%20");
         pos += 3;
    }

    // TMDB API v3 требует api_key и query
    std::string path = "/3/search/movie?api_key=" + apiKey + "&query=" + query_encoded + "&language=ru-RU";
    auto res = client.Get(path.c_str());

    if (res && res->status == 200) {
        auto jRes = nlohmann::json::parse(res->body);
        if (jRes.contains("results") && jRes["results"].is_array()) {
            for (auto& item : jRes["results"]) {
                results.push_back(parseJsonToMovie(item));
            }
        }
    }
    return results;
}

Movie MediaParser::FetchMovieById(int apiId) {
    std::string path = "/3/movie/" + std::to_string(apiId) + "?api_key=" + apiKey + "&language=ru-RU";
    auto res = client.Get(path.c_str());
    if (res && res->status == 200) {
        return parseJsonToMovie(nlohmann::json::parse(res->body));
    }
    return {};
}
