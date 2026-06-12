#pragma once
#include <string>

namespace Model {

struct Sample {
    std::string sampleId;
    std::string name;
    int         unitProductionTime;
    double      yield;
    int         stock;
};

} // namespace Model
