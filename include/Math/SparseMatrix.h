#pragma once
#include <vector>
#include <iostream>
#include "Math/DenseVector.h"

struct Triplet {
    int row;
    int col;
    double value;
};

class SparseMatrix {
public:
    int rows;
    int cols;
    std::vector<double> values;
    std::vector<int> col_indices;
    std::vector<int> row_ptr;
    
    // Temporary storage for construction
    std::vector<Triplet> triplets;
    bool is_finalized = false;

    SparseMatrix(int r = 0, int c = 0);

    void addElement(int r, int c, double val);
    void finalize(); // Convert triplets to CSR
    void clear();
    
    // Matrix-Vector Multiplication
    DenseVector multiply(const DenseVector& vec) const;

    void print() const;
};
