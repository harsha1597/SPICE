#include "Parser.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

void Parser::parseFile(const std::string& filename, Circuit& circuit) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        return;
    }

    std::string line;
    while (std::getline(file, line)) {
        // Remove comments and whitespace
        size_t comment_pos = line.find('*'); // SPICE comment
        if (comment_pos != std::string::npos) {
            line = line.substr(0, comment_pos);
        }
        if (line.empty()) continue;
        
        parseLine(line, circuit);
    }
}

void Parser::parseLine(const std::string& line, Circuit& circuit) {
    std::stringstream ss(line);
    std::string type_name;
    ss >> type_name;

    if (type_name.empty()) return;

    char type = toupper(type_name[0]);
    
    if (type == 'R') {
        std::string n1, n2;
        double val;
        ss >> n1 >> n2 >> val;
        circuit.addComponent(std::make_shared<Resistor>(type_name, circuit.getNodeIndex(n1), circuit.getNodeIndex(n2), val));
    }
    else if (type == 'C') {
        std::string n1, n2;
        double val;
        ss >> n1 >> n2 >> val;
        circuit.addComponent(std::make_shared<Capacitor>(type_name, circuit.getNodeIndex(n1), circuit.getNodeIndex(n2), val));
    }
    else if (type == 'V') {
        std::string n1, n2;
        ss >> n1 >> n2;
        
        // Check for PULSE
        std::string val_str;
        ss >> val_str;
        
        if (val_str.find("PULSE") != std::string::npos || val_str.find("pulse") != std::string::npos) {
            // Parse PULSE parameters: PULSE(v1 v2 td tr tf pw per)
            // Remove "PULSE(" and ")"
            std::string params;
            // Read the rest of the line or parse carefully
            // Simplified: assume space separated after PULSE
            // e.g. V1 1 0 PULSE 0 5 1u 1u 1u 1m 2m
            // or V1 1 0 PULSE(0 5 ...)
            
            // Let's assume simplified format: V1 1 0 PULSE v1 v2 td tr tf pw per
            // If user provides PULSE(..), we need to handle parentheses.
            
            // Re-read the line part for pulse
            // Hacky: just read 7 doubles
            double v1, v2, td, tr, tf, pw, per;
            
            // Handle optional parenthesis
            size_t open_paren = val_str.find('(');
            if (open_paren != std::string::npos) {
                 // Format: PULSE(v1
                 // remove PULSE(
                 val_str = val_str.substr(open_paren + 1);
            }
            
            // If val_str was just "PULSE", read next
            if (val_str == "PULSE" || val_str == "pulse") {
                 ss >> v1;
            } else {
                 // it was PULSE(v1 or similar, try to parse v1
                 // Remove non-numeric if needed?
                 // Let's assume standard stream parsing works if we clean it
                 try {
                     v1 = std::stod(val_str);
                 } catch (...) {
                     ss >> v1;
                 }
            }
            
            ss >> v2 >> td >> tr >> tf >> pw >> per;
            
            auto vsrc = std::make_shared<VoltageSource>(type_name, circuit.getNodeIndex(n1), circuit.getNodeIndex(n2), 0.0);
            vsrc->setPulse(v1, v2, td, tr, tf, pw, per);
            circuit.addComponent(vsrc);
        } else {
            double val = std::stod(val_str);
            circuit.addComponent(std::make_shared<VoltageSource>(type_name, circuit.getNodeIndex(n1), circuit.getNodeIndex(n2), val));
        }
    }
    else if (type == 'I') {
        std::string n1, n2;
        double val;
        ss >> n1 >> n2 >> val;
        circuit.addComponent(std::make_shared<CurrentSource>(type_name, circuit.getNodeIndex(n1), circuit.getNodeIndex(n2), val));
    }
    else if (type == '.') {
        // Control cards
        std::string cmd = type_name;
        std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::toupper);
        
        if (cmd == ".TRAN") {
            double step, stop;
            ss >> step >> stop;
            circuit.time_step = step;
            circuit.stop_time = stop;
            circuit.is_transient = true;
        }
    }
}
