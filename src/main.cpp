#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include "Circuit.h"
#include "Parser.h"
#include "Solver.h"

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Usage: spice_lite <netlist_file>" << std::endl;
        return 1;
    }

    Circuit circuit;
    Parser parser;
    parser.parseFile(argv[1], circuit);

    std::cout << "Parsed circuit with " << circuit.num_nodes - 1 << " nodes and " 
              << circuit.components.size() << " components." << std::endl;

    Solver solver;
    SparseMatrix A;
    DenseVector b;
    DenseVector x;

    if (!circuit.is_transient) {
        // DC Operating Point
        circuit.stampMatrix(A, b, 0.0);
        solver.factorize(A);
        x = solver.solve(b);
        
        std::cout << "DC Operating Point:" << std::endl;
        x.print();
    } else {
        // Transient Analysis
        std::cout << "Starting Transient Analysis..." << std::endl;
        std::cout << "Time,";
        for (int i = 1; i < circuit.num_nodes; ++i) std::cout << "V(" << i << "),";
        std::cout << std::endl;

        // Initial DC solution (t=0)
        // Assume capacitors are open circuit for DC (Geq = 0)
        // But for first step, we need initial conditions.
        // Simple approach: Start from 0 state or solve DC first.
        // Let's solve DC first to set initial v and i.
        bool was_transient = circuit.is_transient;
        circuit.is_transient = false;
        circuit.stampMatrix(A, b, 0.0);
        solver.factorize(A);
        x = solver.solve(b);
        circuit.is_transient = was_transient;

        // Initialize history
        for (auto& comp : circuit.components) {
            if (comp->type == CAPACITOR) {
                auto cap = std::static_pointer_cast<Capacitor>(comp);
                double v1 = (cap->nodes[0] == 0) ? 0.0 : x[cap->nodes[0]-1];
                double v2 = (cap->nodes[1] == 0) ? 0.0 : x[cap->nodes[1]-1];
                cap->prev_voltage = v1 - v2;
                cap->prev_current = 0.0; // Steady state DC current in cap is 0
            }
        }

        double t = 0.0;
        while (t <= circuit.stop_time) {
            // Print current state
            std::cout << t << ",";
            for (int i = 0; i < circuit.num_nodes - 1; ++i) {
                std::cout << x[i] << ",";
            }
            std::cout << std::endl;

            t += circuit.time_step;

            // Stamp and Solve
            circuit.stampMatrix(A, b, t);
            solver.factorize(A);
            x = solver.solve(b);

            // Update history
            for (auto& comp : circuit.components) {
                if (comp->type == CAPACITOR) {
                    auto cap = std::static_pointer_cast<Capacitor>(comp);
                    double v1 = (cap->nodes[0] == 0) ? 0.0 : x[cap->nodes[0]-1];
                    double v2 = (cap->nodes[1] == 0) ? 0.0 : x[cap->nodes[1]-1];
                    double v_new = v1 - v2;
                    
                    // i_{n+1} = Geq * v_{n+1} + Ieq
                    double Geq = (2.0 * cap->value) / circuit.time_step;
                    double Ieq = - (Geq * cap->prev_voltage + cap->prev_current);
                    double i_new = Geq * v_new + Ieq;

                    cap->prev_voltage = v_new;
                    cap->prev_current = i_new;
                }
            }
        }
    }

    return 0;
}
