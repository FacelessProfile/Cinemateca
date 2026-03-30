#pragma once
#include "models.hpp"
#include <vector>
#include <string>
#include <algorithm>

class RabinKarp {
public:
    static std::vector<size_t> Search(const std::string& text, const std::string& pattern) {
        std::vector<size_t> results;
        if (pattern.empty() || text.size() < pattern.size()) return results;
        
        const long long prime = 101;
        const int d = 256;
        long long h = 1, p = 0, t = 0;
        int m = pattern.size(), n = text.size();

        for (int i = 0; i < m - 1; i++) h = (h * d) % prime;
        for (int i = 0; i < m; i++) {
            p = (d * p + (unsigned char)pattern[i]) % prime;
            t = (d * t + (unsigned char)text[i]) % prime;
        }

        for (int i = 0; i <= n - m; i++) {
            if (p == t) {
                if (text.compare(i, m, pattern) == 0) results.push_back(i);
            }
            if (i < n - m) {
                t = (d * (t - (unsigned char)text[i] * h) + (unsigned char)text[i + m]) % prime;
                if (t < 0) t += prime;
            }
        }
        return results;
    }

    // Тот самый метод, который вызывает main.cpp
    static std::vector<Movie*> SearchInDescription(std::vector<Movie>& movies, const std::string& query) {
        std::vector<Movie*> res;
        if (query.empty()) return res;

        std::string q = query;
        std::transform(q.begin(), q.end(), q.begin(), ::tolower);

        for (auto& m : movies) {
            std::string desc = m.description;
            std::transform(desc.begin(), desc.end(), desc.begin(), ::tolower);
            
            if (!Search(desc, q).empty()) {
                res.push_back(&m);
            }
        }
        return res;
    }
};
