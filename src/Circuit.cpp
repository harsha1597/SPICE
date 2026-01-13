#include "Circuit.h"
#include <omp.h>

Circuit::Circuit() {
    // Ground node is always 0
    node_map["0"] = 0;
    node_map["GND"] = 0;
    num_nodes = 1; // 0 is taken
}

int Circuit::getNodeIndex(const std::string& name) {
    if (node_map.find(name) == node_map.end()) {
        node_map[name] = num_nodes++;
    }
    return node_map[name];
}

void Circuit::addComponent(std::shared_ptr<Component> comp) {
    components.push_back(comp);
    if (comp->type == VOLTAGE_SOURCE) {
        num_vsources++;
    }
}

int Circuit::getSystemSize() const {
    return num_nodes - 1 + num_vsources; // Exclude ground (node 0)
}

void Circuit::stampMatrix(SparseMatrix& A, DenseVector& b, double current_time) {
    // Reset matrix and RHS
    // Note: In a real optimized solver, we wouldn't clear and rebuild structure every time if it's static.
    // For "Lite" version, we rebuild or at least re-zero values. 
    // Since SparseMatrix implementation here accumulates triplets, we clear it.
    A.clear();
    b.resize(getSystemSize());
    std::fill(b.values.begin(), b.values.end(), 0.0);

    int v_src_idx = num_nodes - 1; // Starting index for voltage source currents in MNA matrix

    // Parallel stamping with OpenMP
    // Since SparseMatrix::addElement is NOT thread-safe (pushes to vector), 
    // we need thread-local storage or a critical section. 
    // Critical section is easiest for "Lite" but slow. 
    // Better: Each thread builds its own list of triplets, then merge.
    
    int num_threads = omp_get_max_threads();
    std::vector<std::vector<Triplet>> thread_triplets(num_threads);
    std::vector<DenseVector> thread_b(num_threads, DenseVector(getSystemSize()));

    #pragma omp parallel
    {
        int tid = omp_get_thread_num();
        
        #pragma omp for
        for (size_t i = 0; i < components.size(); ++i) {
            auto& comp = components[i];
            
            if (comp->type == RESISTOR) {
                int n1 = comp->nodes[0];
                int n2 = comp->nodes[1];
                double g = 1.0 / comp->value;

                if (n1 != 0) {
                    thread_triplets[tid].push_back({n1-1, n1-1, g});
                    if (n2 != 0) thread_triplets[tid].push_back({n1-1, n2-1, -g});
                }
                if (n2 != 0) {
                    thread_triplets[tid].push_back({n2-1, n2-1, g});
                    if (n1 != 0) thread_triplets[tid].push_back({n2-1, n1-1, -g});
                }
            }
            else if (comp->type == CURRENT_SOURCE) {
                int n_in = comp->nodes[0];
                int n_out = comp->nodes[1];
                double val = comp->value; 
                // Current flows from n_in to n_out? 
                // Convention: I source from n_in to n_out. 
                // KCL at n_in: leaving, so -I. KCL at n_out: entering, so +I.
                // Wait, standard SPICE I src: n+ n- value. Current flows n+ to n-.
                // So enters n- (RHS += I), leaves n+ (RHS -= I).
                
                if (n_in != 0) thread_b[tid][n_in-1] -= val;
                if (n_out != 0) thread_b[tid][n_out-1] += val;
            }
            else if (comp->type == CAPACITOR) {
                if (is_transient) {
                    int n1 = comp->nodes[0];
                    int n2 = comp->nodes[1];
                    double C = comp->value;
                    double Geq = (2.0 * C) / time_step;
                    
                    // Stamp Geq (Resistor in parallel)
                    if (n1 != 0) {
                        thread_triplets[tid].push_back({n1-1, n1-1, Geq});
                        if (n2 != 0) thread_triplets[tid].push_back({n1-1, n2-1, -Geq});
                    }
                    if (n2 != 0) {
                        thread_triplets[tid].push_back({n2-1, n2-1, Geq});
                        if (n1 != 0) thread_triplets[tid].push_back({n2-1, n1-1, -Geq});
                    }

                    // Stamp Ieq (Current Source)
                    // Ieq = - (Geq * v_n + i_n)
                    // Current flows from n1 to n2?
                    // v_n = v1 - v2
                    // i_n is current from n1 to n2
                    // Ieq enters n1, leaves n2 (if positive)
                    // Wait, standard model: Ieq is parallel to Geq.
                    // Total current i_{n+1} = Geq * v_{n+1} + Ieq
                    // KCL at n1: ... + i_{n+1} + ... = 0
                    // ... + Geq * (v1 - v2) + Ieq + ... = 0
                    // So add Ieq to RHS of n1? No, subtract Ieq from RHS of n1 (since it's on LHS).
                    // RHS[n1] -= Ieq
                    // RHS[n2] += Ieq
                    
                    auto cap = std::static_pointer_cast<Capacitor>(comp);
                    double Ieq = - (Geq * cap->prev_voltage + cap->prev_current);
                    
                    if (n1 != 0) thread_b[tid][n1-1] -= Ieq;
                    if (n2 != 0) thread_b[tid][n2-1] += Ieq;
                }
            }
        }
    }

    // Merge thread results
    for (int i = 0; i < num_threads; ++i) {
        A.triplets.insert(A.triplets.end(), thread_triplets[i].begin(), thread_triplets[i].end());
        for (size_t j = 0; j < b.size(); ++j) {
            b[j] += thread_b[i][j];
        }
    }

    // Handle Voltage Sources (Sequential for simplicity in indexing)
    int current_v_idx = 0;
    for (const auto& comp : components) {
        if (comp->type == VOLTAGE_SOURCE) {
            int n_pos = comp->nodes[0];
            int n_neg = comp->nodes[1];
            auto vsrc = std::static_pointer_cast<VoltageSource>(comp);
            double val = vsrc->getVoltage(current_time);
            int row_idx = v_src_idx + current_v_idx;

            // V_pos - V_neg = val
            if (n_pos != 0) {
                A.addElement(row_idx, n_pos-1, 1.0);
                A.addElement(n_pos-1, row_idx, 1.0);
            }
            if (n_neg != 0) {
                A.addElement(row_idx, n_neg-1, -1.0);
                A.addElement(n_neg-1, row_idx, -1.0);
            }
            b[row_idx] = val;
            current_v_idx++;
        }
    }

    // Finalize matrix structure
    A.rows = getSystemSize();
    A.cols = getSystemSize();
    A.finalize();
}
