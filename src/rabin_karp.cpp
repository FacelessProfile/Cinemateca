#pragma once
#include <string>
#include <vector>
#include <cmath>

class RabinKarp {
public:
    // Поиск подстроки pattern в тексте text, возвращает позиции вхождений
    static std::vector<size_t> Search(const std::string& text, const std::string& pattern) {
        const long long prime = 101;
        const int d = 256;
        std::vector<size_t> results;
        
        int n = text.size(), m = pattern.size();
        if (m == 0 || n < m) return results;
        
        long long h = 1, p = 0, t = 0;
        for (int i = 0; i < m-1; i++) h = (h * d) % prime;
        for (int i = 0; i < m; i++) {
            p = (d * p + pattern[i]) % prime;
            t = (d * t + text[i]) % prime;
        }
        for (int i = 0; i <= n - m; i++) {
            if (p == t) {
                bool match = true;
                for (int j = 0; j < m; j++)
                    if (text[i+j] != pattern[j]) { match = false; break; }
                if (match) results.push_back(i);
            }
            if (i < n - m) {
                t = (d * (t - text[i] * h) + text[i+m]) % prime;
                if (t < 0) t += prime;
            }
        }
        return results;
    }
    
    // Поиск фильма по подстроке в любом текстовом поле
    static std::vector<Movie*> SearchInMovies(const std::vector<Movie>& movies, 
                                              const std::string& query) {
        std::vector<Movie*> result;
        std::string q = query;
        // перевод в нижний регистр для нечувствительности к регистру
        for (auto& c : q) c = tolower(c);
        
        for (auto& m : const_cast<std::vector<Movie>&>(movies)) {
            std::string haystack = m.title + " " + m.description + " " + 
                                  [&](){ std::string g; for(const auto&x:m.genres)g+=x+" "; return g; }();
            for (auto& c : haystack) c = tolower(c);
            
            if (!Search(haystack, q).empty()) {
                result.push_back(&m);
            }
        }
        return result;
    }
};