#pragma once
#include "models.hpp"
#include "stats.hpp"
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <cmath>
#include <chrono>
#include <iostream>

class RabinKarp {
public:
    static AlgorithmStats stats;
    
    static std::vector<size_t> Search(const std::string& text, const std::string& pattern, int q = 101) {
        Timer timer;
        timer.startTimer();
        stats.reset();
        
        std::vector<size_t> results;
        if (pattern.empty() || text.size() < pattern.size()) return results;
        
        const int d = 256;
        long long h = 1, p = 0, t = 0;
        int m = pattern.size(), n = text.size();

        for (int i = 0; i < m - 1; i++) {
            stats.iterations++;
            h = (h * d) % q;
        }
        
        for (int i = 0; i < m; i++) {
            stats.iterations++;
            p = (d * p + (unsigned char)pattern[i]) % q;
            t = (d * t + (unsigned char)text[i]) % q;
        }

        for (int i = 0; i <= n - m; i++) {
            stats.comparisons++;
            if (p == t) {
                stats.iterations++;
                bool match = true;
                for (int j = 0; j < m; j++) {
                    stats.comparisons++;
                    if (text[i+j] != pattern[j]) { 
                        match = false; 
                        break; 
                    }
                }
                if (match) {
                    results.push_back(i);
                    stats.swaps++;
                }
            }
            if (i < n - m) {
                t = (d * (t - (unsigned char)text[i] * h) + (unsigned char)text[i + m]) % q;
                if (t < 0) t += q;
            }
        }
        
        stats.executionTimeMs = timer.stopTimerMs();
        return results;
    }

    static std::vector<Movie*> SearchInDescription(std::vector<Movie>& movies, const std::string& query) {
        Timer timer;
        timer.startTimer();
        stats.reset();
        
        std::vector<Movie*> res;
        if (query.empty()) return res;

        std::string q = query;
        std::transform(q.begin(), q.end(), q.begin(), ::tolower);

        for (auto& m : movies) {
            stats.iterations++;
            std::string desc = m.description;
            std::transform(desc.begin(), desc.end(), desc.begin(), ::tolower);
            
            auto positions = Search(desc, q);
            if (!positions.empty()) {
                res.push_back(&m);
            }
        }
        
        stats.executionTimeMs = timer.stopTimerMs();
        stats.elementsProcessed = static_cast<int>(movies.size());
        return res;
    }
    
    static void RunBenchmark() {
        std::string initial_string = "The quick brown fox jumps over the lazy dog. This sentence is often used for typing practice. ";
        initial_string += "The substring we need to include is Xy7fG!pQ. It must appear several times within this text block. ";
        initial_string += "For instance, here it is again: Xy7fG!pQ. The primary goal is to achieve a precise size. ";
        initial_string += "This requires careful calculation and padding at the end. Let's continue writing to add more content. ";
        initial_string += "The substring Xy7fG!pQ should be seamlessly integrated into the flow. Imagine a world where every document was exactly the size you needed. ";
        initial_string += "Here is the substring once more: Xy7fG!pQ. We are getting closer to the target character count. Almost there. ";
        initial_string += "Just a few more words to ensure we hit the exact mark. This is the final sentence. Xy7fG!pQ Done.";
        
        std::string initial_substring = "Xy7fG!pQ";
        
        std::cout << "\n";
        std::cout << "================================================================================\n";
        std::cout << "  АЛГОРИТМ РАБИНА-КАРПА - ПОИСК ПОДСТРОКИ\n";
        std::cout << "================================================================================\n\n";
        
        std::cout << "Прямой поиск:\n";
        std::cout << "Текст строки: " << initial_string.substr(0, 80) << "...\n";
        std::cout << "Текст подстроки: " << initial_substring << "\n";
        std::cout << "Длина строки: " << initial_string.size() << " символов\n";
        std::cout << "Длина подстроки: " << initial_substring.size() << " символов\n";
        
        int direct_comp = 0;
        int n = initial_string.size();
        int m = initial_substring.size();
        auto direct_start = std::chrono::high_resolution_clock::now();
        
        for (int i = 0; i <= n - m; i++) {
            bool match = true;
            for (int j = 0; j < m; j++) {
                direct_comp++;
                if (initial_string[i+j] != initial_substring[j]) {
                    match = false;
                    break;
                }
            }
            if (match) {
                std::cout << "Найдена подстрока на позиции " << i << "\n";
            }
        }
        
        auto direct_end = std::chrono::high_resolution_clock::now();
        double direct_ms = std::chrono::duration<double, std::milli>(direct_end - direct_start).count();
        
        std::cout << "Всего сравнений в прямом поиске: " << direct_comp << "\n";
        std::cout << "Время прямого поиска: " << std::fixed << std::setprecision(4) << direct_ms << " мс\n\n";
        
        int q_values[10] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};
        
        std::cout << "+------------+------------------+------------------+------------------+\n";
        std::cout << "|  Простое q |  Сравнений       |  Найдено         |  Время (мс)      |\n";
        std::cout << "+------------+------------------+------------------+------------------+\n";
        
        for (int i = 0; i < 10; i++) {
            stats.reset();
            auto start = std::chrono::high_resolution_clock::now();
            auto positions = Search(initial_string, initial_substring, q_values[i]);
            auto end = std::chrono::high_resolution_clock::now();
            
            double ms = std::chrono::duration<double, std::milli>(end - start).count();
            
            std::cout << "| " << std::setw(10) << q_values[i]
                      << " | " << std::setw(16) << stats.comparisons
                      << " | " << std::setw(16) << positions.size()
                      << " | " << std::setw(16) << std::fixed << std::setprecision(4) << ms
                      << " |\n";
        }
        std::cout << "+------------+------------------+------------------+------------------+\n\n";
    }
};

AlgorithmStats RabinKarp::stats;