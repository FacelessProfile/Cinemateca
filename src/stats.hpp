#pragma once
#include <chrono>
#include <iostream>
#include <iomanip>
#include <string>
#include <cmath>

struct AlgorithmStats {
    long long comparisons = 0;
    long long swaps = 0;
    long long iterations = 0;
    double executionTimeMs = 0.0;
    int treeHeight = 0;
    double averageWeightedHeight = 0.0;
    int controlSum = 0;
    int elementsProcessed = 0;
    
    void reset() {
        comparisons = 0;
        swaps = 0;
        iterations = 0;
        executionTimeMs = 0.0;
        treeHeight = 0;
        averageWeightedHeight = 0.0;
        controlSum = 0;
        elementsProcessed = 0;
    }
    
    void printHeader(const std::string& algorithmName) const {
        std::cout << "\n+====================================================================+\n";
        std::cout << "| " << std::left << std::setw(66) << algorithmName << " |\n";
        std::cout << "+====================================================================+\n";
    }
    
    void printFooter() const {
        std::cout << "+====================================================================+\n\n";
    }
    
    void print(const std::string& algorithmName) const {
        printHeader(algorithmName);
        std::cout << "| " << std::left << "Сравнений: " << std::right << std::setw(50) << comparisons << " |\n";
        std::cout << "| " << std::left << "Перестановок: " << std::right << std::setw(47) << swaps << " |\n";
        std::cout << "| " << std::left << "Итераций: " << std::right << std::setw(53) << iterations << " |\n";
        std::cout << "| " << std::left << "Время выполнения: " << std::right << std::setw(43) 
                  << std::fixed << std::setprecision(6) << executionTimeMs << " мс |\n";
        if (treeHeight > 0) {
            std::cout << "| " << std::left << "Высота дерева: " << std::right << std::setw(48) << treeHeight << " |\n";
            std::cout << "| " << std::left << "Средневзв. высота: " << std::right << std::setw(42) 
                      << std::fixed << std::setprecision(2) << averageWeightedHeight << " |\n";
        }
        if (controlSum != 0) {
            std::cout << "| " << std::left << "Контрольная сумма: " << std::right << std::setw(42) << controlSum << " |\n";
        }
        if (elementsProcessed > 0) {
            std::cout << "| " << std::left << "Обработано элементов: " << std::right << std::setw(39) << elementsProcessed << " |\n";
        }
        printFooter();
    }
};

class Timer {
private:
    std::chrono::high_resolution_clock::time_point start;
public:
    void startTimer() { start = std::chrono::high_resolution_clock::now(); }
    double stopTimerMs() {
        auto end = std::chrono::high_resolution_clock::now();
        return std::chrono::duration<double, std::milli>(end - start).count();
    }
};