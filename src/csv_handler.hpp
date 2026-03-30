#pragma once
#include "models.hpp"
#include <vector>
#include <string>

class CsvHandler {
public:
    static bool Save(const std::string& path, const std::vector<Movie>& movies);
    static std::vector<Movie> Load(const std::string& path);
    
    static Movie* FindByTitle(std::vector<Movie>& movies, const std::string& title);
    
private:
    static std::string ToLower(const std::string& s); 
    static std::string Escape(const std::string& s);
    static std::vector<std::string> Split(const std::string& s, char delim);
};