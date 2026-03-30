#pragma once
#include "models.hpp"
#include <vector>
#include <algorithm>
#include <string>

class BinarySearch {
public:
    // Находит ВСЕ фильмы с указанным названием
    static std::vector<Movie*> ByTitle(std::vector<Movie>& arr, const std::string& title) {
        std::vector<Movie*> results;
        if (arr.empty()) return results;

        std::sort(arr.begin(), arr.end(), [](const Movie& a, const Movie& b) {
            return a.title < b.title;
        });

        // Используем auto в параметрах лямбды, чтобы она могла сравнивать 
        // и (Movie, string), и (string, Movie)
        auto range = std::equal_range(arr.begin(), arr.end(), title,
            [](const auto& a, const auto& b) {
                // Вспомогательная логика для сравнения разных типов
                if constexpr (std::is_same_v<std::decay_t<decltype(a)>, Movie>)
                    return a.title < b; // Сравнение Movie < string
                else
                    return a < b.title; // Сравнение string < Movie
            });

        for (auto it = range.first; it != range.second; ++it) {
            results.push_back(&(*it));
        }
        return results;
    }

    // Находит ВСЕ фильмы указанного года
    static std::vector<Movie*> ByYear(std::vector<Movie>& arr, int year) {
        std::vector<Movie*> results;
        if (arr.empty()) return results;

        std::sort(arr.begin(), arr.end(), [](const Movie& a, const Movie& b) {
            return a.year < b.year;
        });

        // Аналогично используем универсальную лямбду для года
        auto range = std::equal_range(arr.begin(), arr.end(), year,
            [](const auto& a, const auto& b) {
                if constexpr (std::is_same_v<std::decay_t<decltype(a)>, Movie>)
                    return a.year < b; // Movie < int
                else
                    return a < b.year; // int < Movie
            });

        for (auto it = range.first; it != range.second; ++it) {
            results.push_back(&(*it));
        }
        return results;
    }

    static std::vector<Movie*> ByGenre(std::vector<Movie>& arr, const std::string& genre) {
        std::vector<Movie*> results;
        for (auto& m : arr) {
            if (std::find(m.genres.begin(), m.genres.end(), genre) != m.genres.end()) {
                results.push_back(&m);
            }
        }
        return results;
    }
};
