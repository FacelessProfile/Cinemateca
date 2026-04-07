#include "tree.hpp"
#include <algorithm>
#include <cstdio>
#include <cctype>
#include <iostream>
#include <iomanip>
#include <cmath>

AlgorithmStats FilmTree::stats;

std::string FilmTree::GetKey(const Movie& m, TreeSortField field) {
    char buf[64];
    switch (field) {
        case TreeSortField::ById:
            snprintf(buf, sizeof(buf), "%08d", m.id);
            return buf;
        case TreeSortField::ByTitle: {
            std::string res = m.title;
            std::transform(res.begin(), res.end(), res.begin(), ::tolower);
            return res;
        }
        case TreeSortField::ByYear:
            snprintf(buf, sizeof(buf), "%08d", m.year);
            return buf;
        case TreeSortField::ByRating:
            snprintf(buf, sizeof(buf), "%08d", static_cast<int>(m.rating * 100));
            return buf;
    }
    return "";
}

Vertex* FilmTree::AddVertex(Vertex* root, const std::string& data, int weight, Movie* movie) {
    if (!root) {
        root = new Vertex();
        root->Data = data;
        root->weight = weight;
        root->moviePtr = movie;
        stats.swaps++;
    } else {
        stats.comparisons++;
        if (data < root->Data) {
            root->Left = AddVertex(root->Left, data, weight, movie);
        } else {
            stats.comparisons++;
            root->Right = AddVertex(root->Right, data, weight, movie);
        }
    }
    return root;
}

Vertex* FilmTree::BuildA2Tree(int L, int R, const std::vector<std::string>& data, 
                              const std::vector<int>& weights, const std::vector<Movie*>& ptrs, 
                              Vertex* root, int depth) {
    if (L <= R) {
        stats.iterations++;
        int wes = 0, summa = 0;
        for (int i = L; i <= R; i++) {
            stats.comparisons++;
            wes += weights[i];
        }
        
        int median_index = L;
        for (int i = L; i <= R; i++) {
            stats.comparisons++;
            if (summa < wes/2 && summa + weights[i] >= wes/2) {
                median_index = i; break;
            }
            summa += weights[i];
        }
        
        root = AddVertex(root, data[median_index], weights[median_index], ptrs[median_index]);
        if (root) root->depth = depth;
        
        root = BuildA2Tree(L, median_index - 1, data, weights, ptrs, root, depth + 1);
        root = BuildA2Tree(median_index + 1, R, data, weights, ptrs, root, depth + 1);
    }
    return root;
}

struct SortItem {
    std::string key;
    int weight;
    Movie* ptr;
};

void FilmTree::BuildFromMovies(std::vector<Movie>& movies, TreeSortField field) {
    Timer timer;
    timer.startTimer();
    stats.reset();
    
    if (movies.empty()) return;
    Clear();
    
    std::vector<SortItem> items;
    for (auto& m : movies) {
        int w = static_cast<int>(m.rating * 10);
        items.push_back({GetKey(m, field), std::max(1, w), &m});
        stats.iterations++;
    }
    
    std::sort(items.begin(), items.end(), [](const SortItem& a, const SortItem& b) {
        stats.comparisons++;
        return a.key < b.key;
    });

    int n = items.size();
    std::vector<std::string> data(n);
    std::vector<int> weights(n);
    std::vector<Movie*> ptrs(n);
    
    for (int i = 0; i < n; i++) {
        data[i] = items[i].key; 
        weights[i] = items[i].weight; 
        ptrs[i] = items[i].ptr;
        stats.swaps++;
    }
    
    root = BuildA2Tree(0, n - 1, data, weights, ptrs, root, 0);
    
    // Подсчёт статистики дерева
    stats.treeHeight = CalculateHeight(root);
    long long totalWeightedDepth = 0;
    int totalWeight = 0;
    CalculateWeightedHeight(root, 0, totalWeightedDepth, totalWeight);
    if (totalWeight > 0) {
        stats.averageWeightedHeight = static_cast<double>(totalWeightedDepth) / totalWeight;
    }
    stats.controlSum = totalWeight;
    
    stats.executionTimeMs = timer.stopTimerMs();
    stats.elementsProcessed = static_cast<int>(movies.size());
}

int FilmTree::CalculateHeight(Vertex* node) {
    if (!node) return 0;
    return 1 + std::max(CalculateHeight(node->Left), CalculateHeight(node->Right));
}

void FilmTree::CalculateWeightedHeight(Vertex* node, int depth, 
                                       long long& totalWeightedDepth, int& totalWeight) {
    if (!node) return;
    totalWeightedDepth += depth * node->weight;
    totalWeight += node->weight;
    CalculateWeightedHeight(node->Left, depth + 1, totalWeightedDepth, totalWeight);
    CalculateWeightedHeight(node->Right, depth + 1, totalWeightedDepth, totalWeight);
}

void FilmTree::InOrderRecursive(Vertex* node, std::vector<Movie*>& result, bool ascending) {
    if (!node) return;

    if (ascending) {
        // Стандартный обход (ASC)
        InOrderRecursive(node->Left, result, true);
        if (node->moviePtr) result.push_back(node->moviePtr);
        InOrderRecursive(node->Right, result, true);
    } else {
        // Реверсивный обход (DESC)
        InOrderRecursive(node->Right, result, false);
        if (node->moviePtr) result.push_back(node->moviePtr);
        InOrderRecursive(node->Left, result, false);
    }
}

std::vector<Movie*> FilmTree::InOrderTraversal(bool ascending) {
    std::vector<Movie*> result;
    InOrderRecursive(root, result, ascending);
    return result;
}

void FilmTree::ClearRecursive(Vertex* node) {
    if (!node) return;
    ClearRecursive(node->Left);
    ClearRecursive(node->Right);
    delete node;
    stats.swaps++;
}

void FilmTree::Clear() {
    ClearRecursive(root);
    root = nullptr;
}

void FilmTree::RunBenchmark() {
    std::cout << "\n";
    std::cout << "| " << std::left << std::setw(76) << "ДЕРЕВО А2 - ПОСТРОЕНИЕ И СТАТИСТИКА" << " |\n";
    std::cout << "\n";
    
    std::cout << "+";
    std::cout << std::setw(8) << "n" << " | ";
    std::cout << std::setw(12) << "Время(мс)" << " | ";
    std::cout << std::setw(10) << "Высота" << " | ";
    std::cout << std::setw(18) << "Средневзв.высота" << " | ";
    std::cout << std::setw(14) << "Контр.сумма" << " |\n";
    
    std::cout << "\n";
    
    for (int size = 100; size <= 1000; size += 100) {
        std::vector<Movie> test;
        for (int i = 0; i < size; i++) {
            Movie m;
            m.id = i;
            m.title = "Film_" + std::to_string(i);
            m.year = 2000 + (i % 30);
            m.rating = 5.0f + static_cast<float>(i % 5);
            test.push_back(m);
        }
        
        FilmTree tree;
        auto start = std::chrono::high_resolution_clock::now();
        tree.BuildFromMovies(test, TreeSortField::ById);
        auto end = std::chrono::high_resolution_clock::now();
        
        double ms = std::chrono::duration<double, std::milli>(end - start).count();
        
        std::cout << "|";
        std::cout << std::setw(7) << size << " | ";
        std::cout << std::setw(11) << std::fixed << std::setprecision(4) << ms << " | ";
        std::cout << std::setw(9) << FilmTree::stats.treeHeight << " | ";
        std::cout << std::setw(17) << std::setprecision(2) << FilmTree::stats.averageWeightedHeight << " | ";
        std::cout << std::setw(13) << FilmTree::stats.controlSum << " |\n";
    }
    
    std::cout << "\n";
    std::cout << "\n";
}

