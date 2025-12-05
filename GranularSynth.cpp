#include "GranularSynth.h"
#include <Bela.h>
#include <cstdlib> //For rand()
#include <libraries/sndfile/sndfile.h>

GranularSynth::GranularSynth(float sampleRate, const std::string& filename, float grainSizeMs, float playbackSpeed, int maxGrains)
    : sampleRate(sampleRate), grainSizeMs(grainSizeMs), playbackSpeed(playbackSpeed), maxGrains(maxGrains) {
    if (!loadAudioSample(filename)) {
        rt_printf("Failed to load audio sample.\n");
    }
    initializeGrains();
}

//Load audio sample 
bool GranularSynth::loadAudioSample(const std::string& filename) {
    SF_INFO sfInfo;
    SNDFILE* sndfile = sf_open(filename.c_str(), SFM_READ, &sfInfo);
    if (!sndfile) {
        rt_printf("Error opening audio file: %s\n", filename.c_str());
        return false;
    }

    audioSampleLength = sfInfo.frames;
    audioSample.resize(audioSampleLength);

    //Read the file
    std::vector<float> buffer(audioSampleLength * sfInfo.channels);
    sf_readf_float(sndfile, buffer.data(), audioSampleLength);

    //Average to mono if the file is stereo or multi-channel
    for (int i = 0; i < audioSampleLength; ++i) {
        float sum = 0.0f;
        for (int ch = 0; ch < sfInfo.channels; ++ch) {
            sum += buffer[i * sfInfo.channels + ch];
        }
        audioSample[i] = sum / sfInfo.channels;
    }

    sf_close(sndfile);
    return true;
}

//Initialize grains with default values
void GranularSynth::initializeGrains() {
    grainSizeSamples = static_cast<int>(grainSizeMs * 0.001 * sampleRate);
    grains.resize(maxGrains);
    for (auto& grain : grains) {
        grain.active = false;
    }
}

//Trigger a new grain at a start position
void GranularSynth::triggerGrain(int position) {
    for (auto& grain : grains) {
        if (!grain.active) {
            grain.startSample = position;
            grain.currentSample = grain.startSample;
            grain.speed = playbackSpeed;
            grain.active = true;
            break;
        }
    }
}

//Process all active grains and mix them into a single output sample
float GranularSynth::processGrains() {
    float output = 0.0f;
    int activeGrains = 0;

    for (auto& grain : grains) {
        if (grain.active) {
            if (grain.currentSample < grain.startSample + grainSizeSamples) {
                int idx = static_cast<int>(grain.currentSample);
                float frac = grain.currentSample - idx;
                float sample = (1 - frac) * audioSample[idx] + frac * audioSample[idx + 1];
                
                //Add grain's sample to the output
                output += sample;
                grain.currentSample += grain.speed;
                activeGrains++;
            } else {
                grain.active = false;
            }
        }
    }

    //Normalize the output by the number of active grains
    if (activeGrains > 0)
        output /= activeGrains;

    return output;
}
