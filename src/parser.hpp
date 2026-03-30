#pragma once
#define CPPHTTPLIB_OPENSSL_SUPPORT
#include "httplib.h"
#include "nlohmann/json.hpp"
#include "models.hpp"

class MediaParser {
public:
    MediaParser();
    Movie FetchMovieById(int apiId);
    std::vector<Movie> SearchMovies(std::string query);
    
private:
    httplib::Client client;
    // ВСТАВЬ СВОЙ КЛЮЧ ТУТ:
    const std::string apiKey = "a5be82e27535912132ab5bd6fa9a223b"; 
    
    std::string stripTags(std::string text);
    Movie parseJsonToMovie(const nlohmann::json& j);
};
