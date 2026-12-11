#pragma once
#include "v014/AcidSequencer303.h"
#include "SeqParams.h"
#include "ScaleGuide.h"
#include <array>

// Sound-independent pattern payload. No synth, Drive, transport latch or MIDI map.
struct PatternData {
    std::array<float,19> base{}; // legacy sequence settings 22..40
    std::array<float,seqparam::seqFollow-seqparam::First+1> settings{};
    std::array<jc303seq014::StepData303,64> steps{};
    ScaleGuide guide;
};
