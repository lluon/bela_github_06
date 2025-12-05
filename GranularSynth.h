#ifndef GRANULARSYNTH_H
#define GRANULARSYNTH_H

#include <string>
#include <vector>

class GranularSynth {
public:
    GranularSynth(float sampleRate, const std::string& filename, float grainSizeMs, float playbackSpeed, int maxGrains);
    
    //Public methods for controlling grains
    void triggerGrain(int Position);
    float processGrains();

    //Getters for sample length and grain size (for mapping positions)
    int getAudioSampleLength() const { return audioSampleLength; }
    int getGrainSizeSamples() const { return grainSizeSamples; }

private:
    //Sample and playback parameters
    float sampleRate;
    std::vector<float> audioSample;
    int audioSampleLength;
    float grainSizeMs;
    int grainSizeSamples;
    float playbackSpeed;
    int maxGrains;

    //Grain
    struct Grain {
        int startSample;
        int currentSample;
        float speed;
        bool active;
    };

    std::vector<Grain> grains;

    //Private helper functions
    bool loadAudioSample(const std::string& filename);
    void initializeGrains();
};

#endif //GRANULARSYNTH_H
