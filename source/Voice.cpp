#include "Voice.h"

void Voice::Init(float sampleRate, size_t blockSize)
{
    oscA.Init(sampleRate);
    oscB.Init(sampleRate);

    trillClk.Init(2.0f, sampleRate);
    panClk.Init(1.0f, sampleRate);

    trillEnvA.Init(sampleRate);
    trillEnvA.SetMin(0.0);
    trillEnvA.SetMax(1.f);
    trillEnvA.SetCurve(0.0f);

    trillEnvB.Init(sampleRate);
    trillEnvB.SetMin(0.0);
    trillEnvB.SetMax(1.f);
    trillEnvB.SetCurve(0.0f);

    touchEnv.Init(sampleRate, blockSize);
    touchEnv.SetAttackTime(15.0f);
    touchEnv.SetDecayTime(0.0f);
    touchEnv.SetSustainLevel(1.0f);
    touchEnv.SetReleaseTime(15.0f);

    xFade.Init(CROSSFADE_CPOW);
    xFadeFreqs.Init(CROSSFADE_EXP);
    xFadeFilt.Init(CROSSFADE_EXP);

    //voice steal de-clicker
    STEAL_STEP = 1.0f / (0.03f * sampleRate);

    //Smooth Coeffs
    smoothCoef = 1.0f / (0.05f * sampleRate);
    retriggerSmoothCoef = 1.0f / (0.1f * sampleRate);
    mixSmoothCoef = 1.0f / (0.004f * sampleRate);
    panSmoothCoef = 1.0f / (0.3f * sampleRate);
    xFadeSmoothCoef = 1.0f / (0.005f * sampleRate);

    filt.Init(sampleRate);
    filt.SetGains(20.0f, 20.0);
}

void Voice::UpdateParams(const VoiceParams& params)
{
    params_ = params;

    float pitchMult = pitch;
    float pitchMultTrill = 1.0f;
    float pitchMultOscA = 1.0f;
    float pitchMultOscB = 1.0f;

    switch (params_.trackingMode) {
        case (TRACKING_BOTH):
            pitchMultTrill = pitchMult;
            pitchMultOscA = pitchMult;
            pitchMultOscB = pitchMult;
            break;
        case (TRACKING_OSC):
            pitchMultOscA = pitchMult;
            pitchMultOscB = pitchMult;
            break;
    }

    switch (params_.modMode) {
        case (MOD_MODE_1):
            rungModA = 1.0f; 
            rungModB = 1.0f; 
            fmodA = 1.0f; 
            fmodB = 1.0f;
            fmodTrill = 1.0f;
            widthAMod = 0.0f;
            widthBMod = 0.0f;
            break;
        case (MOD_MODE_2):
            rungModA = exp2f((rungOutA) * 1.0f * modDepth);
            rungModB = exp2f((rungOutB) * 1.0f * modDepth);
            fmodA = 1.0f;
            fmodB = 1.0f;
            fmodTrill = 1.0f;
            widthAMod = 0.0f;
            widthBMod = 0.0f;
            break;
        case (MOD_MODE_3):
            rungModA = exp2f((rungOutA) * 2.0f * modDepth);
            rungModB = exp2f((rungOutB) * -2.0f * modDepth);
            fmodA = exp2f((oscBValue * params_.widthB) * 3.0f * modDepth);
            fmodB = exp2f((oscAValue * params_.widthA) * -3.0f * modDepth);
            fmodTrill = exp2f(((1.0f + rungOutA) + (1.0f + rungOutB)) * modDepth * modDepth);
            widthAMod = 0.0f;
            widthBMod = 0.0f;
            break;
    }

    baseTrillFreq =  pitchMultTrill * fmap(params_.trillFreq, MIN_TRILL_FREQ, MAX_TRILL_FREQ, Mapping::LOG);
    baseOscAFreq = pitchMultOscA * fmap(params_.oscAFreq, MIN_OSC_FREQ, MAX_OSC_FREQ, Mapping::LOG);
    baseOscBFreq = pitchMultOscB * fmap(params_.oscBFreq, MIN_OSC_FREQ, MAX_OSC_FREQ, Mapping::LOG);

    float xFadeFreqsPosAmt = 0.0f;
    if (params_.pitchSwap) {
        xFadeFreqsPosAmt = 1.0f;
    }
    fonepole(xFadeFreqsPos, xFadeFreqsPosAmt, xFadeSmoothCoef);
    xFadeFreqs.SetPos(xFadeFreqsPos);

    float baseOscBFreqHalf = baseOscBFreq * 0.5f;
    float xFadeFreqA = xFadeFreqs.Process(baseOscAFreq, baseOscBFreqHalf);
    oscA.SetFreq(fmodA * rungModA * xFadeFreqA); 
    oscA.SetPDMode(params_.morphMode);

    float baseOscAFreqHalf = baseOscAFreq * 0.5f;
    float xFadeFreqB = xFadeFreqs.Process(baseOscBFreq, baseOscAFreqHalf);
    oscB.SetFreq(fmodB * rungModB * xFadeFreqB);
    oscB.SetPDMode(params_.morphMode);

    trillClk.SetFreq(fmodTrill * baseTrillFreq);
    trillClk.SetDistance(params_.distance);
    float trillPeriod = 1.0f / baseTrillFreq;
    float minWidth = 0.2f * trillPeriod;
    float maxWidth = 1.0f * trillPeriod;

    panClk.SetFreq(pitchMult * 1.0f);

    float widthA = fclamp(params_.widthA + widthAMod, 0.0f, 1.0f);
    float widthB = fclamp(params_.widthB + widthBMod, 0.0f, 1.0f);

    float baseWidthA = minWidth + widthA * (maxWidth - minWidth);
    float baseWidthB = minWidth + widthB * (maxWidth - minWidth);
    float skew = 0.1 + params_.shape * 0.8f;
    float skewAtk = skew;
    float skewDec = 1.0f - skew;

    float trillEnvAtkA = fmaxf(skewAtk * baseWidthA, 0.00003f);
    float trillEnvDecA = fmaxf(skewDec * baseWidthA, 0.00003f);
    trillEnvAtkB = fmaxf(skewAtk * baseWidthB, 0.00003f);
    trillEnvDecB = fmaxf(skewDec * baseWidthB, 0.00003f);

    trillEnvA.SetTime(ADENV_SEG_ATTACK, trillEnvAtkA);
    trillEnvA.SetTime(ADENV_SEG_DECAY, trillEnvDecA);
    trillEnvB.SetTime(ADENV_SEG_ATTACK, trillEnvAtkB);
    trillEnvB.SetTime(ADENV_SEG_DECAY, trillEnvDecB);

    touchEnv.SetAttackTime(params_.touchEnvAtk);
    touchEnv.SetReleaseTime(params_.touchEnvRel);

    fonepole(xFadeAmt, params_.distance, mixSmoothCoef);
    xFade.SetPos(xFadeAmt);

    fonepole(modMult, params_.modMult, xFadeSmoothCoef);

    fonepole(xFadeFiltAmt, params_.filterAmtTarget, 0.14f * xFadeSmoothCoef);
    xFadeFilt.SetPos(xFadeFiltAmt);
    filt.SetBand1(1.5f * xFadeFreqA, fmap(params_.widthA, 0.5f, 7.0f, Mapping::LINEAR));
    filt.SetBand2(1.5f * xFadeFreqB, fmap(params_.widthB, 0.5f, 7.0f, Mapping::LINEAR));
}


float Voice::Process(float noise)
{

    if (resetTrillClk) { 
        trillClk.Reset();                
        retriggerGainTarget = 0.0f;
    } 

    auto trillClkVal = trillClk.Process();
    if ((trillClkVal[0] == 1) && (lastTrillClkVal[0] == 0)) {

        runglerA.setThreshold(-1.0f + params_.widthB * 2.0f);
        runglerA.shift(oscAValue);        

        if (runglerA.getFirstBit()) { rungOutA = -1.0f + 2.0f * runglerA.getOutput() + 0.2f; }  
        switch (params_.trillTrigMode) {
            case (TRILL_TRIG_MODE_1):
                trillEnvA.Trigger();
                break;
            case (TRILL_TRIG_MODE_2):
                if (runglerA.getFirstBit() || resetTrillClk) { trillEnvA.Trigger(); } 
                break;
        }
    }
    if (((trillClkVal[1] == 1) && (lastTrillClkVal[1] == 0))) {

        runglerB.setThreshold(-1.0f + params_.widthA * 2.0f);
        runglerB.shift(oscBValue);        
        if (runglerB.getFirstBit()) { rungOutB = -1.0f + 2.0f * runglerB.getOutput() + 0.2f; }

        // trillEnvB.SetTime(ADENV_SEG_ATTACK, trillEnvAtkB);
        // trillEnvB.SetTime(ADENV_SEG_DECAY, trillEnvDecB);

        switch (params_.trillTrigMode) {
            case (TRILL_TRIG_MODE_1):
                if (touchEnvLevel > 0.01f) { trillEnvB.Trigger(); retriggerGainTarget = 1.0f; }
                break;
            case (TRILL_TRIG_MODE_2):
                if (runglerB.getFirstBit() && touchEnvLevel > 0.01f) { trillEnvB.Trigger(); retriggerGainTarget = 1.0f; }
                break;
        }
    }
    lastTrillClkVal = trillClkVal;

    auto panClkVal = panClk.Process();
    if ((panClkVal == 1) && lastPanClkVal == 0) {
        runglerPan.setThreshold(0.0f);
        runglerPan.shift(0.5f * (oscAValue + oscBValue));
        rungOutPan = runglerPan.getOutput();
        panLTarget = QuarterSine(1.0f - rungOutPan);
        panRTarget = QuarterSine(rungOutPan);
    }
    lastPanClkVal = panClkVal;
    fonepole(panL, panLTarget, panSmoothCoef);
    fonepole(panR, panRTarget, panSmoothCoef);
    fonepole(modDepth, params_.modDepth * modMult, smoothCoef);
    fonepole(morph, params_.morph, smoothCoef);

    touchEnvLevel = touchEnv.Process(gate);
    trillEnvALevel = trillEnvA.Process();
    trillEnvBLevel = trillEnvB.Process();

    switch (params_.modMode) {
        case (MOD_MODE_1):
            morphModA = modDepth * trillEnvALevel;
            morphModB = modDepth * trillEnvBLevel;
            break;
        case (MOD_MODE_2):
            morphModA = modDepth * 0.0f; 
            morphModB = modDepth * 0.0f;
            break;
        case (MOD_MODE_3):
            morphModA = modDepth * 0.0f; 
            morphModB = modDepth * 0.0f;
            break;
    }
    // mA = fclamp(morph + morphModA, 0.0f, 1.0f);
    // mB = fclamp(morph + morphModB, 0.0f, 1.0f);
    fonepole(mA, fclamp(morph + morphModA, 0.0f, 1.0f), smoothCoef);
    fonepole(mB, fclamp(morph + morphModB, 0.0f, 1.0f), smoothCoef);

    oscA.SetPhaseDistortion(mA);
    oscB.SetPhaseDistortion(mB);

    oscAValue = oscA.Process();
    oscBValue = oscB.Process();

    float outA = trillEnvALevel * oscAValue;

    retriggerGain += (retriggerGainTarget - retriggerGain) * retriggerSmoothCoef;
    float outB = trillEnvBLevel * oscBValue * retriggerGain;

    float oscMix = xFade.Process(outA, outB);

    float filtered = 0.1f * XOR16f(oscAValue, oscBValue) + 0.9f * filt.Process(noise);
    float mix = xFadeFilt.Process(oscMix, filtered);
    
    float out =  touchEnvLevel * mix;

    if (stealFade) {

        out *= stealGain;

        if (!fadeUp) {
            stealGain -= STEAL_STEP;
            if (stealGain <= 0.0f) {
                Start(pendingPitch);
                gate = pendingGate;
                UpdateParams(params_);
                fadeUp = true;
            }
        }

        if (fadeUp) {
            stealGain += STEAL_STEP;
            if (stealGain >= 1.0f) {
                stealGain = 1.0f;
                fadeUp = false;
                stealFade = false;
            }
        }
    }

    if (resetTrillClk) { resetTrillClk = false; }

    return out;
}

float Voice::QuarterSine(float x)
{
    float x2 = x * x;
    return x * (1.570f + x2 * (-0.643f + x2 * 0.0727f));
}

float Voice::GetPanLeft()
{
    return panL;
}

float Voice::GetPanRight()
{
    return panR;
}

float Voice::XOR16f(float f1, float f2)
{
    int16_t a = static_cast<int16_t>(f1 * 32767.0f);
    int16_t b = static_cast<int16_t>(f2 * 32767.0f);

    int16_t result = a ^ b;

    return static_cast<float>(result / 32768.0f);
}

void Voice::Start(float p) { 
    pitch = p;
    resetTrillClk = true;
    gate = true;
}


void Voice::StealFadeStart(float p) {
    stealFade = true;
    fadeUp = false;
    pendingPitch = p;
    pendingGate = true;
}

void Voice::Release() {
    if (stealFade && !fadeUp) pendingGate = false; // release arrived before the pending start
    gate = false;
}


float Voice::GetPitch() {
    return pitch;
}

bool Voice::IsGateOn() { return gate == true; }
bool Voice::IsActive() { return touchEnv.IsRunning(); }
bool Voice::IsInRelease() { return touchEnv.GetCurrentSegment() == ADSR_SEG_RELEASE; }
bool Voice::IsInAttack() { return touchEnv.GetCurrentSegment() == ADSR_SEG_ATTACK; }
float Voice::GetTouchEnvLvl() { return touchEnvLevel; }