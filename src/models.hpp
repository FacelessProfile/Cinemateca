#pragma once
#include <string>
#include <vector>
#include <set>

struct CastMember {
    int id;
    std::string name;
    std::string character;
};

struct Movie {
    int id = 0;
    std::string title;
    std::string description;
    int year = 0;
    double rating = 0.0;
    std::vector<std::string> genres;
    std::vector<CastMember> cast; 
    std::string streamLink;
    std::string posterUrl;
};

struct Actor {
    int id;
    std::string name;
    std::string description;
    long int birthdate; // timestamp
    std::set<int> filmsIds;
    std::string photo;
};


