#include "tree.hpp"
#include <algorithm>
#include <cstdio>
#include <cctype>

std::string FilmTree::GetKey(const Movie& m, TreeSortField field) {
    char buf[64];
    switch (field) {
        case TreeSortField::ById:
            snprintf(buf, sizeof(buf), "%08d", m.id);
            return buf;
        case TreeSortField::ByTitle: {
            std::string res = m.title;
            std::transform(res.begin(), res.end(), res.begin(), ::tolower);
            return res; // Для алфавитной сортировки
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
    } else if (data < root->Data) {
        root->Left = AddVertex(root->Left, data, weight, movie);
    } else if (data >= root->Data) { // >= позволяет хранить фильмы с одинаковым годом/рейтингом
        root->Right = AddVertex(root->Right, data, weight, movie);
    }
    return root;
}

Vertex* FilmTree::BuildA2Tree(int L, int R, const std::vector<std::string>& data, const std::vector<int>& weights, const std::vector<Movie*>& ptrs, Vertex* root) {
    if (L <= R) {
        int wes = 0, summa = 0;
        for (int i = L; i <= R; i++) wes += weights[i];
        
        int median_index = L;
        for (int i = L; i <= R; i++) {
            if (summa < wes/2 && summa + weights[i] >= wes/2) {
                median_index = i; break;
            }
            summa += weights[i];
        }
        root = AddVertex(root, data[median_index], weights[median_index], ptrs[median_index]);
        root = BuildA2Tree(L, median_index - 1, data, weights, ptrs, root);
        root = BuildA2Tree(median_index + 1, R, data, weights, ptrs, root);
    }
    return root;
}

struct SortItem {
    std::string key;
    int weight;
    Movie* ptr;
};

void FilmTree::BuildFromMovies(std::vector<Movie>& movies, TreeSortField field) {
    if (movies.empty()) return;
    Clear();
    
    std::vector<SortItem> items;
    for (auto& m : movies) {
        int w = static_cast<int>(m.rating * 10);
        items.push_back({GetKey(m, field), std::max(1, w), &m});
    }
    
    // ВАЖНО: Дерево А2 собирается только из отсортированного массива!
    std::sort(items.begin(), items.end(), [](const SortItem& a, const SortItem& b) {
        return a.key < b.key;
    });

    int n = items.size();
    std::vector<std::string> data(n);
    std::vector<int> weights(n);
    std::vector<Movie*> ptrs(n);
    
    for (int i = 0; i < n; i++) {
        data[i] = items[i].key; weights[i] = items[i].weight; ptrs[i] = items[i].ptr;
    }
    
    root = BuildA2Tree(0, n - 1, data, weights, ptrs, root);
}

void FilmTree::InOrderRecursive(Vertex* node, std::vector<Movie*>& result) {
    if (!node) return;
    InOrderRecursive(node->Left, result);
    if (node->moviePtr) result.push_back(node->moviePtr);
    InOrderRecursive(node->Right, result);
}

std::vector<Movie*> FilmTree::InOrderTraversal() {
    std::vector<Movie*> result;
    InOrderRecursive(root, result);
    return result;
}

void FilmTree::ClearRecursive(Vertex* node) {
    if (!node) return;
    ClearRecursive(node->Left);
    ClearRecursive(node->Right);
    delete node; // Использовать delete вместо free, так как создавали через new
}

void FilmTree::Clear() {
    ClearRecursive(root);
    root = nullptr;
}
