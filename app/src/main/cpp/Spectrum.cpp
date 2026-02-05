#include "Spectrum.h"
#include <cstring>

Spectrum::Spectrum(int windowSize, double sampleRate)
    : mWindowSize(windowSize),
      mHalf(windowSize / 2),
      mSampleRate(sampleRate),
      mWindow(windowSize, 1.0f),
      mProcessed(windowSize, 0.0f),
      mWindowScale(1.0),
      mFFTSize(windowSize),
      mFFTBuffer(windowSize, 0.0f)
{
    mFFT = initializeFFT(mFFTSize);   // <<< moved here
}

std::vector<float> Spectrum::analyze(
    const float* data,
    int dataLength,
    Algorithm algorithm,
    WindowFunction windowFunction)
{
    std::fill(mProcessed.begin(), mProcessed.end(), 0.0f);

    buildWindow(windowFunction);
    computeWindowScale();

    computeSpectrum(data, dataLength, algorithm);

    return std::vector<float>(
        mProcessed.begin(),
        mProcessed.begin() + mHalf
    );
}

void Spectrum::computeSpectrum(
    const float* data,
    int dataLength,
    Algorithm algorithm)
{
    std::vector<float> in(mWindowSize);
    std::vector<float> out(mWindowSize);
    std::vector<float> out2(mWindowSize);  // imaginary parts
    int start = 0;
    int windows = 0;

    // Clear accumulator
    std::fill(mProcessed.begin(), mProcessed.end(), 0.0f);

    while (start + mWindowSize <= dataLength) {

        applyWindow(data, in.data(), start);  // in = data[start:start+win]*window

        if (algorithm == Algorithm::Spectrum) {
            powerSpectrum(in.data(), out.data());
            for (int i = 0; i < mHalf; ++i)
                mProcessed[i] += out[i];
        }
        else if (algorithm == Algorithm::Autocorrelation ||
                 algorithm == Algorithm::CubeRootAutocorrelation ||
                 algorithm == Algorithm::EnhancedAutocorrelation) {

            auto r = realFFT(in.data(), out.data(), out2.data());

            // Compute power
            for (int i = 0; i < mWindowSize; ++i)
                in[i] = out[i]*out[i] + out2[i]*out2[i];

            // Apply sqrt or cube root
            if (algorithm == Algorithm::Autocorrelation)
                for (int i = 0; i < mWindowSize; ++i)
                    in[i] = std::sqrt(in[i]);
            else
                for (int i = 0; i < mWindowSize; ++i)
                    in[i] = std::cbrt(in[i]);  // cube root

            // FFT again
            r = realFFT(in.data(), out.data(), out2.data());

            for (int i = 0; i < mHalf; ++i)
                mProcessed[i] += out[i];

            // EnhancedAutocorrelation peak pruning
            if (algorithm == Algorithm::EnhancedAutocorrelation) {
                // normalize by windows later
                // we can apply pruning after the loop
            }
        }
        else if (algorithm == Algorithm::Cepstrum) {
            auto r = realFFT(in.data(), out.data(), out2.data());

            float minPower = 1e-20f * mWindowSize * mWindowSize;
            for (int i = 0; i < mWindowSize; ++i) {
                float power = out[i]*out[i] + out2[i]*out2[i];
                in[i] = std::log(std::max(power, minPower));
            }

            inverseRealFFT(in.data(), nullptr, out.data(), out2.data());

            for (int i = 0; i < mHalf; ++i)
                mProcessed[i] += out[i];
        }

        start += mHalf;  // 50% overlap
        ++windows;
    }

    if (windows == 0)
        return;

    // Final scaling / conversion
    if (algorithm == Algorithm::Spectrum) {
        double scale = mWindowScale / windows;
        for (int i = 0; i < mHalf; ++i) {
            double v = mProcessed[i] * scale;
            mProcessed[i] = 10.0f * std::log10(std::max(v, 1e-20));
        }
    }
    else if (algorithm == Algorithm::Autocorrelation || 
             algorithm == Algorithm::CubeRootAutocorrelation ||
             algorithm == Algorithm::EnhancedAutocorrelation) {

        for (int i = 0; i < mHalf; ++i)
            mProcessed[i] /= windows;

        if (algorithm == Algorithm::EnhancedAutocorrelation) {
            // Peak pruning as in Tolonen & Karjalainen
            std::vector<float> tmp(mHalf);
            for (int i = 0; i < mHalf; ++i)
                tmp[i] = std::max(mProcessed[i], 0.0f);

            for (int i = 0; i < mHalf; ++i) {
                if (i % 2 == 0)
                    mProcessed[i] -= tmp[i / 2];
                else
                    mProcessed[i] -= 0.5f * (tmp[i / 2] + tmp[i / 2 + 1]);
                if (mProcessed[i] < 0.0f) mProcessed[i] = 0.0f;
            }
        }
    }
    else if (algorithm == Algorithm::Cepstrum) {
        for (int i = 0; i < mHalf; ++i)
            mProcessed[i] /= windows;
    }
}

void Spectrum::computeWindowScale()
{
    double sum = 0.0;
    for (float w : mWindow)
        sum += w;

    if (sum > 0.0)
        mWindowScale = 4.0 / (sum * sum);
    else
        mWindowScale = 1.0;
}

void Spectrum::applyWindow(
    const float* input,
    float* output,
    int offset)
{
    for (int i = 0; i < mWindowSize; ++i) {
        output[i] = mWindow[i] * input[offset + i];
    }
}


void Spectrum::buildWindow(WindowFunction type)
{
    std::fill(mWindow.begin(), mWindow.end(), 1.0f);

    const int N = mWindowSize;
    const double twoPiOverN = 2.0 * M_PI / N;

    switch (type) {

    case WindowFunction::Rectangular:
        // Do nothing (all ones)
        break;

    case WindowFunction::Bartlett:
    {
        // Triangular window (Audacity-style)
        const int nPairs = (N - 1) / 2;
        const float denom = N / 2.0f;

        mWindow[0] = 0.0f;
        for (int i = 1; i <= nPairs; ++i) {
            const float value = i / denom;
            mWindow[i] *= value;
            mWindow[N - i] *= value;
        }
        break;
    }

    case WindowFunction::Hann:
    {
        // coeff0 = 0.5, coeff1 = -0.5
        for (int i = 0; i < N; ++i)
            mWindow[i] *= 0.5 - 0.5 * std::cos(i * twoPiOverN);
        break;
    }

    case WindowFunction::Hamming:
    {
        // coeff0 = 0.54, coeff1 = -0.46
        for (int i = 0; i < N; ++i)
            mWindow[i] *= 0.54 - 0.46 * std::cos(i * twoPiOverN);
        break;
    }

    case WindowFunction::Blackman:
    {
        // coeff0 = 0.42, coeff1 = -0.5, coeff2 = 0.08
        const double twoPi = twoPiOverN;
        const double fourPi = 2.0 * twoPi;
        for (int i = 0; i < N; ++i)
            mWindow[i] *=
                0.42
              - 0.5  * std::cos(i * twoPi)
              + 0.08 * std::cos(i * fourPi);
        break;
    }

    case WindowFunction::BlackmanHarris:
    {
        // coeff0 = 0.35875, coeff1 = -0.48829, coeff2 = 0.14128, coeff3 = -0.01168
        const double twoPi = twoPiOverN;
        const double fourPi = 2.0 * twoPi;
        const double sixPi  = 3.0 * twoPi;
        for (int i = 0; i < N; ++i)
            mWindow[i] *=
                0.35875
              - 0.48829 * std::cos(i * twoPi)
              + 0.14128 * std::cos(i * fourPi)
              - 0.01168 * std::cos(i * sixPi);
        break;
    }

    case WindowFunction::Welch:
    {
        const float NF = static_cast<float>(N);
        for (int i = 0; i < N; ++i) {
            const float x = i / NF;
            mWindow[i] *= 4.0f * x * (1.0f - x);
        }
        break;
    }

    case WindowFunction::Gaussian25:
    case WindowFunction::Gaussian35:
    case WindowFunction::Gaussian45:
    {
        const double a =
            (type == WindowFunction::Gaussian25) ? 2.5 :
            (type == WindowFunction::Gaussian35) ? 3.5 : 4.5;

        const double A = -2.0 * a * a;
        const float NF = static_cast<float>(N);

        for (int i = 0; i < N; ++i) {
            const float x = i / NF;
            mWindow[i] *= std::exp(A * (0.25f + x * x - x));
        }
        break;
    }

    default:
        break;
    }
}

Spectrum::FFTParam Spectrum::initializeFFT(int fftSize)
{
    Spectrum::FFTParam h;
    h.points = fftSize / 2;

    h.sinTable.resize(h.points * 2);
    h.bitReversed.resize(h.points);

    for (int i = 0; i < h.points; ++i) {
        int temp = 0;
        for (int mask = h.points / 2; mask > 0; mask >>= 1) {
            temp = (temp >> 1) + ((i & mask) ? h.points : 0);
        }
        h.bitReversed[i] = temp;
    }

    for (int i = 0; i < h.points; ++i) {
        const int j = h.bitReversed[i];
        h.sinTable[j]     = -std::sin(2.0 * M_PI * i / (2.0 * h.points));
        h.sinTable[j + 1] = -std::cos(2.0 * M_PI * i / (2.0 * h.points));
    }

    return h;
}

void Spectrum::realFFTf(float* buffer, const Spectrum::FFTParam& h)
{
    float *A, *B;
    const float *sptr;
    float *endptr1, *endptr2;

    int butterflies = h.points / 2;
    endptr1 = buffer + h.points * 2;

    while (butterflies > 0) {
        A = buffer;
        B = buffer + butterflies * 2;
        sptr = h.sinTable.data();

        while (A < endptr1) {
            float sin = *sptr++;
            float cos = *sptr++;

            endptr2 = B;
            while (A < endptr2) {
                float v1 = *B * cos + *(B + 1) * sin;
                float v2 = *B * sin - *(B + 1) * cos;

                *B = (*A + v1);
                *(A++) = *(B++) - 2.0f * v1;
                *B = (*A - v2);
                *(A++) = *(B++) + 2.0f * v2;
            }

            A = B;
            B += butterflies * 2;
        }
        butterflies >>= 1;
    }

    // --- Real-input postprocessing ---
    const int* br1 = h.bitReversed.data() + 1;
    const int* br2 = h.bitReversed.data() + h.points - 1;

    while (br1 < br2) {
        float sin = h.sinTable[*br1];
        float cos = h.sinTable[*br1 + 1];

        A = buffer + *br1;
        B = buffer + *br2;

        float HRminus = *A - *B;
        float HRplus  = HRminus + (*B * 2);
        float HIminus = *(A + 1) - *(B + 1);
        float HIplus  = HIminus + (*(B + 1) * 2);

        float v1 = sin * HRminus - cos * HIplus;
        float v2 = cos * HRminus + sin * HIplus;

        *A       = (HRplus + v1) * 0.5f;
        *B       = *A - v1;
        *(A + 1) = (HIminus + v2) * 0.5f;
        *(B + 1) = *(A + 1) - HIminus;

        ++br1;
        --br2;
    }

    // Center bin
    A = buffer + *br1 + 1;
    *A = -*A;

    // DC + Nyquist
    float v1 = buffer[0] - buffer[1];
    buffer[0] += buffer[1];
    buffer[1] = v1;
}

Spectrum::FFTOutput Spectrum::realFFT(const float* RealIn, float* RealOut, float* ImagOut)
{
    FFTParam hFFT = initializeFFT(mWindowSize);
    // Copy input into buffer
    std::memcpy(mFFTBuffer.data(), RealIn, sizeof(float) * mFFTSize);

    // Perform FFT in-place
    realFFTf(mFFTBuffer.data(), hFFT);   // Pass by reference, no &

    // Copy FFT output into real/imag arrays
    RealOut[0] = mFFTBuffer[0];             // DC
    ImagOut[0] = 0.0f;
    RealOut[mWindowSize/2] = mFFTBuffer[1];  // Nyquist
    ImagOut[mWindowSize/2] = 0.0f;

    for (int i = 1; i < mWindowSize/2; ++i) {
        int j = hFFT.bitReversed[i];
        RealOut[i] = mFFTBuffer[j];
        ImagOut[i] = mFFTBuffer[j + 1];
    }

    // Fill upper half using conjugate symmetry
    for (int i = mWindowSize/2 + 1; i < mWindowSize; ++i) {
        RealOut[i] =  RealOut[mWindowSize - i];
        ImagOut[i] = -ImagOut[mWindowSize - i];
    }

    Spectrum::FFTOutput result{RealOut, ImagOut};
    return result;
}

float* Spectrum::inverseRealFFT(const float* RealIn, const float* ImagIn,
                                float* RealOut, float* bffInit)
{
    FFTParam hFFT = initializeFFT(mWindowSize);

    float* ipFFT = bffInit;

    // Pack the real and imaginary components
    for (int i = 0; i < mWindowSize / 2; ++i) {
        ipFFT[2*i]   = RealIn[i];
        ipFFT[2*i+1] = (ImagIn ? ImagIn[i] : 0.0f);
    }

    // Put the Nyquist component in the imaginary part of DC
    ipFFT[1] = RealIn[mWindowSize / 2];

    // Perform inverse FFT
    inverseRealFFTf(ipFFT, &hFFT);

    // Reorder to time-domain
    RealOut = reorderToTime(&hFFT, ipFFT, RealOut);

    return RealOut;
}

void Spectrum::inverseRealFFTf(float* buffer, const FFTParam* h)
{
    float *A, *B;
    const float *sptr;
    const float *endptr1, *endptr2;
    const int* br1;
    float HRplus, HRminus, HIplus, HIminus;
    float v1, v2, sin, cos;

    int ButterfliesPerGroup = h->points / 2;

    // Massage input to get real output sequence
    A = buffer + 2;
    B = buffer + h->points * 2 - 2;
    br1 = h->bitReversed.data() + 1;

    while (A < B) {
        sin = h->sinTable[*br1];
        cos = h->sinTable[*br1 + 1];
        HRplus = (HRminus = *A - *B) + (*B * 2);
        HIplus = (HIminus = *(A + 1) - *(B + 1)) + (*(B + 1) * 2);
        v1 = (sin * HRminus + cos * HIplus);
        v2 = (cos * HRminus - sin * HIplus);
        *A = (HRplus + v1) * 0.5f;
        *B = *A - v1;
        *(A + 1) = (HIminus - v2) * 0.5f;
        *(B + 1) = *(A + 1) - HIminus;

        A += 2;
        B -= 2;
        br1++;
    }

    // Handle center bin
    *(A + 1) = -*(A + 1);

    // Handle DC and Fs/2 bins
    v1 = 0.5f * (buffer[0] + buffer[1]);
    v2 = 0.5f * (buffer[0] - buffer[1]);
    buffer[0] = v1;
    buffer[1] = v2;

    // Standard butterfly loop
    endptr1 = buffer + h->points * 2;
    while (ButterfliesPerGroup > 0) {
        A = buffer;
        B = buffer + ButterfliesPerGroup * 2;
        sptr = h->sinTable.data();

        while (A < endptr1) {
            endptr2 = B;
            while (A < endptr2) {
                v1 = *B * *(sptr++) - *(B + 1) * *(sptr++);
                v2 = *B * *(sptr - 2) + *(B + 1) * *(sptr - 1);
                *B = (*A + v1) * 0.5f;
                *(A++) = *B - v1;
                *B = (*A + v2) * 0.5f;
                *(A++) = *B - v2;
                B += 2;
            }
            A = B;
            B += ButterfliesPerGroup * 2;
        }
        ButterfliesPerGroup >>= 1;
    }
}

float* Spectrum::reorderToTime(const FFTParam* hFFT, const float* buffer, float* TimeOut)
{
    for (int i = 0; i < hFFT->points; ++i) {
        TimeOut[i * 2]   = buffer[hFFT->bitReversed[i]];
        TimeOut[i * 2 + 1] = buffer[hFFT->bitReversed[i] + 1];
    }
    return TimeOut;
}

void Spectrum::powerSpectrum(const float* input, float* output)
{
    std::memcpy(
        mFFTBuffer.data(),
        input,
        sizeof(float) * mFFTSize
    );

    realFFTf(mFFTBuffer.data(), mFFT);

    const int half = mFFTSize / 2;

    output[0] = mFFTBuffer[0] * mFFTBuffer[0];
    output[half] = mFFTBuffer[1] * mFFTBuffer[1];

    for (int i = 1; i < half; ++i) {
        const int j = mFFT.bitReversed[i];
        const float re = mFFTBuffer[j];
        const float im = mFFTBuffer[j + 1];
        output[i] = re * re + im * im;
    }
}
