#include "Math/SparseMatrix.h"
#include <algorithm>
#include <stdexcept>

SparseMatrix::SparseMatrix(int r, int c) : rows(r), cols(c) {}

void SparseMatrix::addElement(int r, int c, double val) {
    if (is_finalized) {
        throw std::runtime_error("Cannot add elements after finalization");
    }
    triplets.push_back({r, c, val});
}

void SparseMatrix::finalize() {
    if (is_finalized) return;

    // Sort triplets by row, then column
    std::sort(triplets.begin(), triplets.end(), [](const Triplet& a, const Triplet& b) {
        if (a.row != b.row) return a.row < b.row;
        return a.col < b.col;
    });

    // Convert to CSR
    row_ptr.assign(rows + 1, 0);
    values.clear();
    col_indices.clear();

    int current_row = 0;
    int nnz = 0;

    for (const auto& t : triplets) {
        // Handle duplicate entries by summing them (common in MNA stamping)
        if (!values.empty() && col_indices.back() == t.col && current_row == t.row) {
             values.back() += t.value;
             continue;
        }

        while (current_row < t.row) {
            row_ptr[++current_row] = nnz;
        }
        
        values.push_back(t.value);
        col_indices.push_back(t.col);
        nnz++;
    }
    
    while (current_row < rows) {
        row_ptr[++current_row] = nnz;
    }

    is_finalized = true;
    triplets.clear();
}

void SparseMatrix::clear() {
    values.clear();
    col_indices.clear();
    row_ptr.clear();
    triplets.clear();
    is_finalized = false;
}

DenseVector SparseMatrix::multiply(const DenseVector& vec) const {
    if (vec.size() != (size_t)cols) {
        throw std::invalid_argument("Vector size mismatch");
    }

    DenseVector result(rows);
    for (int i = 0; i < rows; ++i) {
        double sum = 0.0;
        for (int j = row_ptr[i]; j < row_ptr[i+1]; ++j) {
            sum += values[j] * vec[col_indices[j]];
        }
        result[i] = sum;
    }
    return result;
}

void SparseMatrix::print() const {
    std::cout << "SparseMatrix (" << rows << "x" << cols << "):" << std::endl;
    for (int i = 0; i < rows; ++i) {
        for (int j = row_ptr[i]; j < row_ptr[i+1]; ++j) {
            std::cout << "(" << i << ", " << col_indices[j] << ") = " << values[j] << std::endl;
        }
    }
}
