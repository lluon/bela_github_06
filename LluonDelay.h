#pragma once
#include <cmath>
#include <algorithm>

class LluonDelay {
public:
    LluonDelay(int sampleRate, int maxDelaySamples = 48000)
        : sr(sampleRate), maxDelay(maxDelaySamples)
    {
        buffer = new float[maxDelay];
        std::fill(buffer, buffer + maxDelay, 0.0f);
        writeIndex = 0;
    }

    ~LluonDelay() { delete[] buffer; }

    void setTime(float ms) {
        delaySamples = std::min(int(ms * sr / 1000.0f), maxDelay - 1);
    }

    void setFeedback(float f) {
        if(f < 0.0f) f = 0.0f;
        if(f > 0.99f) f = 0.99f;
        feedback = f;
    }

    void setDiffusion(float d) {
        if(d < 0.0f) d = 0.0f;
        if(d > 1.0f) d = 1.0f;
        diffusion = d;
    }

    float process(float input) {
        int readIndex = writeIndex - delaySamples;
        if(readIndex < 0) readIndex += maxDelay;

        float delayed = buffer[readIndex];

        // simple diffusion
        float out = delayed * (1.0f - diffusion) + input * diffusion;

        // feedback
        buffer[writeIndex] = input + delayed * feedback;

        writeIndex = (writeIndex + 1) % maxDelay;
        return out;
    }

private:
    int sr;
    int maxDelay;
    int writeIndex;
    int delaySamples = 1000;
    float feedback = 0.5f;
    float diffusion = 0.2f;
    float* buffer;
};
