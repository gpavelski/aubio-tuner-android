#pragma once
#include <string>

struct AubioSettings {
    std::string mode;
    int bufferSize;
    int hopSize;
    float silenceDb;
    float tolerance;
};
