#pragma once
#include "models.hpp"
#include "stats.hpp"
#include <vector>
#include <string>

enum class TreeSortField { ById, ByTitle, ByYear, ByRating };

struct Vertex {
    std::string Data;
    int balance;
    int weight;
    bool use;
    Vertex* Left;
    Vertex* Right;
    Movie* moviePtr;
    int depth;
    
    Vertex() : Data(""), balance(0), weight(0), use(false),
               Left(nullptr), Right(nullptr), moviePtr(nullptr), depth(0) {}
};

class FilmTree {
public:
    Vertex* root = nullptr;
    static AlgorithmStats stats;
    
    void BuildFromMovies(std::vector<Movie>& movies, TreeSortField field = TreeSortField::ById);
    std::vector<Movie*> InOrderTraversal(bool ascending = true);
    void Clear();
    
    static void RunBenchmark();
    
private:
    static std::string GetKey(const Movie& m, TreeSortField field);
    Vertex* AddVertex(Vertex* root, const std::string& data, int weight, Movie* movie);
    Vertex* BuildA2Tree(int L, int R, const std::vector<std::string>& data, 
                       const std::vector<int>& weights, const std::vector<Movie*>& ptrs, 
                       Vertex* root, int depth = 0);
    void InOrderRecursive(Vertex* node, std::vector<Movie*>& result, bool ascending);
    void ClearRecursive(Vertex* node);
    int CalculateHeight(Vertex* node);
    void CalculateWeightedHeight(Vertex* node, int depth, long long& totalWeightedDepth, int& totalWeight);
};
