#pragma once
#include <vector>
#include <iostream>
#include <cmath>

class DenseVector {
public:
    std::vector<double> values;

    DenseVector(size_t size = 0) : values(size, 0.0) {}

    size_t size() const { return values.size(); }
    void resize(size_t size) { values.resize(size, 0.0); }

    double& operator[](size_t i) { return values[i]; }
    const double& operator[](size_t i) const { return values[i]; }

    void print() const {
        for (double val : values) {
            std::cout << val << " ";
        }
        std::cout << std::endl;
    }
};
