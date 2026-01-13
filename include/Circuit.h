#pragma once
#include <vector>
#include <memory>
#include <map>
#include <string>
#include "Component.h"
#include "Math/SparseMatrix.h"
#include "Math/DenseVector.h"

class Circuit {
public:
    std::vector<std::shared_ptr<Component>> components;
    std::map<std::string, int> node_map;
    int num_nodes = 0;
    int num_vsources = 0;

    // Analysis parameters
    double time_step = 0.0;
    double stop_time = 0.0;
    bool is_transient = false;

    Circuit();

    int getNodeIndex(const std::string& name);
    void addComponent(std::shared_ptr<Component> comp);
    
    // MNA Matrix Assembly
    void stampMatrix(SparseMatrix& A, DenseVector& b, double current_time = 0.0);
    
    // Helper to get matrix size (nodes + voltage sources)
    int getSystemSize() const;
};
