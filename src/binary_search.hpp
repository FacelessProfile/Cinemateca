#pragma once
#include "models.hpp"
#include "stats.hpp"
#include <vector>
#include <algorithm>
#include <string>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <chrono>

class BinarySearch {
public:
    static AlgorithmStats stats;
    
    static std::vector<Movie*> ByTitle(std::vector<Movie>& arr, const std::string& title) {
        Timer timer;
        timer.startTimer();
        stats.reset();
        
        std::vector<Movie*> results;
        if (arr.empty()) return results;

        std::sort(arr.begin(), arr.end(), [](const Movie& a, const Movie& b) {
            stats.comparisons++;
            return a.title < b.title;
        });
        stats.iterations++;

        auto range = std::equal_range(arr.begin(), arr.end(), title,
            [](const auto& a, const auto& b) {
                stats.comparisons++;
                if constexpr (std::is_same_v<std::decay_t<decltype(a)>, Movie>)
                    return a.title < b;
                else
                    return a < b.title;
            });

        for (auto it = range.first; it != range.second; ++it) {
            stats.iterations++;
            results.push_back(&(*it));
        }
        
        stats.executionTimeMs = timer.stopTimerMs();
        stats.elementsProcessed = static_cast<int>(arr.size());
        return results;
    }

    static std::vector<Movie*> ByYear(std::vector<Movie>& arr, int year) {
        Timer timer;
        timer.startTimer();
        stats.reset();
        
        std::vector<Movie*> results;
        if (arr.empty()) return results;

        std::sort(arr.begin(), arr.end(), [](const Movie& a, const Movie& b) {
            stats.comparisons++;
            return a.year < b.year;
        });
        stats.iterations++;

        auto range = std::equal_range(arr.begin(), arr.end(), year,
            [](const auto& a, const auto& b) {
                stats.comparisons++;
                if constexpr (std::is_same_v<std::decay_t<decltype(a)>, Movie>)
                    return a.year < b;
                else
                    return a < b.year;
            });

        for (auto it = range.first; it != range.second; ++it) {
            stats.iterations++;
            results.push_back(&(*it));
        }
        
        stats.executionTimeMs = timer.stopTimerMs();
        stats.elementsProcessed = static_cast<int>(arr.size());
        return results;
    }

    static std::vector<Movie*> ByGenre(std::vector<Movie>& arr, const std::string& genre) {
        Timer timer;
        timer.startTimer();
        stats.reset();
        
        std::vector<Movie*> results;
        for (auto& m : arr) {
            stats.iterations++;
            for (const auto& g : m.genres) {
                stats.comparisons++;
                if (g == genre) {
                    results.push_back(&m);
                    break;
                }
            }
        }
        
        stats.executionTimeMs = timer.stopTimerMs();
        stats.elementsProcessed = static_cast<int>(arr.size());
        return results;
    }
    
    static void RunBenchmark() {
        std::string searchTitle = "Film_50";
        
        std::cout << "Число для поиска: 50 \n\n";
        
        std::cout << "+------------+------------------+------------------+\n";
        std::cout << "|     N      |  Сф              |    log2(N)       |\n";
        std::cout << "+------------+------------------+------------------+\n";

        for (int i = 1; i <= 10; i++) {
            int n = 100 * i;
            std::vector<Movie> test;
            
            // Заполняем как FillInc - возрастающая последовательность
            for (int j = 0; j < n; j++) {
                Movie m;
                m.id = j;
                m.title = "Film_" + std::to_string(j);
                m.year = 2000 + (j % 25);
                m.rating = 5.0f + (j % 5);
                test.push_back(m);
            }
            
            // Выполняем поиск
            auto results = BinarySearch::ByTitle(test, searchTitle);
            
            double theory = std::log2(n);
            
            std::cout << "| " << std::setw(10) << n 
                      << " | " << std::setw(16) << stats.comparisons
                      << " | " << std::setw(16) << static_cast<int>(theory)
                      << " |\n";
        }

        std::cout << "+------------+------------------+------------------+\n\n\n\n\n";
        
        for (int i = 1; i <= 10; i++) {
            int n = 100 * i;
            std::vector<Movie> test;
            
            for (int j = 0; j < n; j++) {
                Movie m;
                m.id = j;
                m.title = "Film_" + std::to_string(j);
                m.year = 2000 + (j % 25);
                m.rating = 5.0f + (j % 5);
                test.push_back(m);
            }
            
            auto results = BinarySearch::ByTitle(test, searchTitle);
            
            if (!results.empty()) {
                std::cout << "Элемент " << searchTitle << " найден в массиве размером " 
                          << n << " на позиции " << (results[0]->id) << "\n";
            } else {
                std::cout << "Элемент " << searchTitle << " не найден в массиве размером " 
                          << n << "\n";
            }
        }
        std::cout << "+------------+------------------+\n\n\n\n\n";
        
        std::cout << "+------------+------------------+\n";
        std::cout << "|     N      |  Время (мс)      |\n";
        std::cout << "+------------+------------------+\n";
        
        for (int i = 1; i <= 10; i++) {
            int n = 100 * i;
            std::vector<Movie> test;
            
            for (int j = 0; j < n; j++) {
                Movie m;
                m.id = j;
                m.title = "Film_" + std::to_string(j);
                m.year = 2000 + (j % 25);
                m.rating = 5.0f + (j % 5);
                test.push_back(m);
            }
            
            auto start = std::chrono::high_resolution_clock::now();
            auto results = BinarySearch::ByTitle(test, searchTitle);
            auto end = std::chrono::high_resolution_clock::now();
            
            double ms = std::chrono::duration<double, std::milli>(end - start).count();
            
            std::cout << "| " << std::setw(10) << n 
                      << " | " << std::setw(16) << std::fixed << std::setprecision(4) << ms
                      << " |\n";
        }
        std::cout << "+------------+------------------+\n\n";
    }
};

AlgorithmStats BinarySearch::stats;