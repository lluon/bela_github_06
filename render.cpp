#include <Bela.h>
#include <libraries/Trill/Trill.h>
#include "GranularSynth.h"
#include "LluonDelay.h"

// --------------------------------------------------------
// GLOBAL OBJECTS
// --------------------------------------------------------
GranularSynth* granularSynth = nullptr;
Trill touchSensor;
LluonDelay lluonDelay(22050); // Delay at 22 kHz

// --------------------------------------------------------
// TRILL DATA
// --------------------------------------------------------
float gTouchPosition[2] = {0.5f, 0.5f};
float gTouchSize = 0.0f;
float gLastXPos = 0.5f;
float gLastYPos = 0.5f;
float gLastTouchSize = 0.0f;

// --------------------------------------------------------
// AUXILIARY TASK TO READ TRILL
// --------------------------------------------------------
void loop(void*) {
    while(!Bela_stopRequested()) {
        touchSensor.readI2C();

        float x = touchSensor.compoundTouchHorizontalLocation();
        float y = touchSensor.compoundTouchLocation();
        float s = touchSensor.compoundTouchSize();

        if(x >= 0.0f) gLastXPos = x;
        if(y >= 0.0f) gLastYPos = y;
        if(s >= 0.0f) gLastTouchSize = s;

        gTouchPosition[0] = gLastXPos;
        gTouchPosition[1] = gLastYPos;
        gTouchSize = gLastTouchSize;

        usleep(10000); // 10 ms
    }
}

AuxiliaryTask gTrillTask;

// --------------------------------------------------------
// SETUP
// --------------------------------------------------------
bool setup(BelaContext *context, void *userData)
{
    granularSynth = new GranularSynth(context->audioSampleRate, "Ornella.wav", 100.0f, 1.0f, 50);
    if(!granularSynth) {
        rt_printf("Failed to create GranularSynth\n");
        return false;
    }

    if(touchSensor.setup(1, Trill::SQUARE) != 0) {
        rt_printf("Failed to setup Trill sensor on I2C bus 1\n");
        return false;
    }

    gTrillTask = Bela_createAuxiliaryTask(loop, 90, "Trill Loop", nullptr);
    Bela_scheduleAuxiliaryTask(gTrillTask);

    return true;
}

// --------------------------------------------------------
// RENDER LOOP
// --------------------------------------------------------
void render(BelaContext *context, void *userData)
{
    static float lfoPhase = 0.0f;

    for(unsigned int n = 0; n < context->audioFrames; n++) {

        float touchX = gTouchPosition[0];
        float touchY = gTouchPosition[1];
        float touchSize = gTouchSize;

        // Grain start from X
        int startSample = touchX * (granularSynth->getAudioSampleLength() - granularSynth->getGrainSizeSamples());
        granularSynth->triggerGrain(startSample);

        float in = granularSynth->processGrains();

        // Modulated delay (chorus)
        float minDelay = 20.0f;
        float maxDelay = 500.0f;
        float baseDelay = minDelay + touchX * (maxDelay - minDelay);

        float lfoRate = 0.25f; // Hz
        float lfoDepth = 5.0f; // ms
        lfoPhase += lfoRate / 22050.0f;
        if(lfoPhase > 1.0f) lfoPhase -= 1.0f;
        float lfo = sinf(lfoPhase * 2.0f * M_PI) * lfoDepth;
        lluonDelay.setTime(baseDelay + lfo);

        // Feedback from Y
        float minFB = 0.1f;
        float maxFB = 0.9f;
        lluonDelay.setFeedback(minFB + touchY * (maxFB - minFB));

        // Diffusion from touch size
        float minDiff = 0.05f;
        float maxDiff = 0.9f;
        lluonDelay.setDiffusion(minDiff + touchSize * (maxDiff - minDiff));

        // Process delay
        float out = lluonDelay.process(in);

        // Write output
        for(unsigned int ch = 0; ch < context->audioOutChannels; ch++) {
            audioWrite(context, n, ch, out);
        }
    }
}

// --------------------------------------------------------
// CLEANUP
// --------------------------------------------------------
void cleanup(BelaContext *context, void *userData)
{
    delete granularSynth;
    granularSynth = nullptr;
}
