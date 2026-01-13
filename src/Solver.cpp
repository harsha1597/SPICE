#include "Solver.h"
#include <cmath>
#include <iostream>

Solver::Solver() : n(0) {}

void Solver::factorize(const SparseMatrix& A) {
    n = A.rows;
    L_rows.assign(n, {});
    U_rows.assign(n, {});

    // Copy A to U initially (Doolittle: A = LU)
    // We'll operate on U and build L.
    // Actually, for Doolittle, we want to eliminate A to get U.
    // Let's use a working copy "Work" which starts as A.
    
    // Initialize Work matrix (using maps for sparsity)
    std::vector<std::map<int, double>> Work(n);
    for (int i = 0; i < n; ++i) {
        for (int j = A.row_ptr[i]; j < A.row_ptr[i+1]; ++j) {
            Work[i][A.col_indices[j]] = A.values[j];
        }
    }

    // Gaussian Elimination with partial pivoting (omitted for Lite, assuming stable/diagonal dominant)
    for (int k = 0; k < n; ++k) {
        // Pivot: Work[k][k]
        double pivot = Work[k][k];
        if (std::abs(pivot) < 1e-12) {
            // Simple pivot fix for singular matrices in circuit sim (e.g. floating nodes)
            // In a real solver, we'd pivot or throw.
            // std::cerr << "Warning: Small pivot at " << k << std::endl;
            pivot = 1e-12; 
        }

        U_rows[k] = Work[k]; // The k-th row of U is the current k-th row of Work

        // Eliminate column k in rows i > k
        for (int i = k + 1; i < n; ++i) {
            if (Work[i].count(k)) {
                double factor = Work[i][k] / pivot;
                L_rows[i][k] = factor; // Store multiplier in L

                // Subtract factor * row k from row i
                // Work[i] = Work[i] - factor * Work[k]
                // Only need to update columns j >= k (since j < k are already 0)
                // Actually, we only care about j >= k+1 for the next steps.
                
                for (auto const& [col, val] : U_rows[k]) {
                    if (col > k) { // Only affect upper triangular part
                        Work[i][col] -= factor * val;
                        // Remove zeros to keep sparse?
                        if (std::abs(Work[i][col]) < 1e-14) {
                            Work[i].erase(col);
                        }
                    }
                }
                Work[i].erase(k); // Element k is eliminated
            }
        }
    }
}

DenseVector Solver::solve(const DenseVector& b) {
    if (b.size() != (size_t)n) return DenseVector();

    // Forward Substitution: Ly = b
    // L has 1s on diagonal (implicit)
    DenseVector y(n);
    for (int i = 0; i < n; ++i) {
        double sum = 0.0;
        for (auto const& [col, val] : L_rows[i]) {
            if (col < i) {
                sum += val * y[col];
            }
        }
        y[i] = b[i] - sum;
    }

    // Backward Substitution: Ux = y
    DenseVector x(n);
    for (int i = n - 1; i >= 0; --i) {
        double sum = 0.0;
        for (auto const& [col, val] : U_rows[i]) {
            if (col > i) {
                sum += val * x[col];
            }
        }
        if (U_rows[i].count(i)) {
            x[i] = (y[i] - sum) / U_rows[i].at(i);
        } else {
            x[i] = 0; // Should not happen if non-singular
        }
    }

    return x;
}
