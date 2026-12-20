#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>
// Optional host-side RC high-pass approximation, not a calibrated SMS board.
// Apply after speed resampling at 44.1 kHz; preserve core PCM and save states.
class AcCoupling {
    double previousInput_=0, previousOutput_=0;
    double pole_=std::exp(-2.0*3.14159265358979323846*20.0/44100.0);
public:
    void reset() noexcept {previousInput_=previousOutput_=0;}
    std::int16_t process(std::int16_t input) noexcept {
        const double output=pole_*(previousOutput_+double(input)-previousInput_);
        previousInput_=input; previousOutput_=output;
        return static_cast<std::int16_t>(std::clamp(std::lround(output),-32768L,32767L));
    }
    void process(std::int16_t* data,std::size_t count) noexcept {
        for(std::size_t i=0;i<count;++i)data[i]=process(data[i]);
    }
};
