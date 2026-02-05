#include "Spectrum.h"
#include <vector>
#include <mutex>

// Global spectrum state (DEFINED HERE)
Spectrum* gSpectrum = nullptr;
std::vector<float> gLastSpectrum;
std::mutex gSpectrumMutex;
