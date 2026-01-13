#pragma once
#include <string>
#include <vector>
#include "Circuit.h"

class Parser {
public:
    void parseFile(const std::string& filename, Circuit& circuit);
    
private:
    void parseLine(const std::string& line, Circuit& circuit);
};
