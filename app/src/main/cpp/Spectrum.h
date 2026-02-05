#pragma once

#include <vector>
#include <cmath>
#include <cstdint>

class Spectrum
{
public:
    enum class Algorithm {
        Spectrum,
        Autocorrelation,
        CubeRootAutocorrelation,
        EnhancedAutocorrelation,
        Cepstrum
    };

    enum class WindowFunction {
        Rectangular,
        Bartlett,
        Hamming,
        Hann,
        Blackman,
        BlackmanHarris,
        Welch,
        Gaussian25,
        Gaussian35,
        Gaussian45
    };

    Spectrum(int windowSize, double sampleRate);

    std::vector<float> analyze(
        const float* data,
        int dataLength,
        Algorithm algorithm,
        WindowFunction windowFunction
    );

private:

    /* =========================
       FFT helpers (legacy-mapped)
       ========================= */
    struct FFTParam {
        int points;                    // N / 2
        std::vector<float> sinTable;   // size: points * 2
        std::vector<int> bitReversed;  // size: points
    };

    struct FFTOutput {
        float* RealPart;
        float* ImagPart;
    };

    /* =========================
       Configuration
       ========================= */
    int mWindowSize;
    int mHalf;
    double mSampleRate;

    /* =========================
       Internal buffers
       ========================= */
    std::vector<float> mWindow;
    std::vector<float> mProcessed;

    double mWindowScale;   // == wss from original SpectrumAnalyst

    /* =========================
       Core processing
       ========================= */
    void computeSpectrum(
        const float* data,
        int dataLength,
        Algorithm algorithm
    );

    void powerSpectrum(
        const float* input, 
        float* output
    );
    
    void realFFTf(
        float* buffer, 
        const FFTParam& h
    );

    FFTOutput realFFT(
        const float* RealIn, 
        float* RealOut, 
        float* ImagOut
    );

    float* inverseRealFFT(
        const float* RealIn, 
        const float* ImagIn,
        float* RealOut, 
        float* bffInit
    );

    void inverseRealFFTf(
        float* buffer, 
        const FFTParam* h
    );

    float* reorderToTime(
        const FFTParam* hFFT, 
        const float* buffer, 
        float* TimeOut
    );

    FFTParam initializeFFT(
        int fftSize
    );
    
    void applyWindow(
        const float* input,
        float* output,
        int offset
    );

    FFTParam mFFT;
    
    /* =========================
       Window helpers
       ========================= */
    void buildWindow(WindowFunction type);
    void computeWindowScale();

    int mFFTSize;                 // typically same as mWindowSize
    std::vector<float> mFFTBuffer; // buffer used for FFT computation

};