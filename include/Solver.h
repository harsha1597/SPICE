#pragma once
#include "Math/SparseMatrix.h"
#include "Math/DenseVector.h"
#include <vector>
#include <map>

class Solver {
public:
    // LU Factors stored as vector of maps for easy fill-in handling during factorization
    // L is lower triangular with 1s on diagonal (implicit)
    // U is upper triangular
    std::vector<std::map<int, double>> L_rows;
    std::vector<std::map<int, double>> U_rows;
    int n;

    Solver();

    void analyze(const SparseMatrix& A); // Symbolic analysis (optional/combined)
    void factorize(const SparseMatrix& A); // Numeric factorization
    DenseVector solve(const DenseVector& b); // Forward/Backward substitution
};
