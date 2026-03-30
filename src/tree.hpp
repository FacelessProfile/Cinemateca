#pragma once
#include "models.hpp"
#include <vector>
#include <string>

// Добавили ByTitle
enum class TreeSortField { ById, ByTitle, ByYear, ByRating };

struct Vertex {
    std::string Data; // Теперь ключ - строка!
    int balance;
    int weight;
    bool use;
    Vertex* Left;
    Vertex* Right;
    Movie* moviePtr;
    
    Vertex() : Data(""), balance(0), weight(0), use(false),
               Left(nullptr), Right(nullptr), moviePtr(nullptr) {}
};

class FilmTree {
public:
    Vertex* root = nullptr;
    
    void BuildFromMovies(std::vector<Movie>& movies, TreeSortField field = TreeSortField::ById);
    std::vector<Movie*> InOrderTraversal();
    void Clear();
    
private:
    static std::string GetKey(const Movie& m, TreeSortField field);
    
    Vertex* AddVertex(Vertex* root, const std::string& data, int weight, Movie* movie);
    Vertex* BuildA2Tree(int L, int R, const std::vector<std::string>& data, const std::vector<int>& weights, const std::vector<Movie*>& ptrs, Vertex* root);
    
    void InOrderRecursive(Vertex* node, std::vector<Movie*>& result);
    void ClearRecursive(Vertex* node);
};
