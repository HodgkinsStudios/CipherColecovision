#pragma once
#include <chrono>
#include <cstdint>

// Exact rational host deadline accumulator based on the core's CPU clocks
// and number of T-states per video frame. No frames are skipped or duplicated.
// A short wakeup delay is recovered by shortening a subsequent sleep. A long
// stall is rebased to prevent unbounded catch-up bursts.
class FramePacer {
public:
    using Clock=std::chrono::steady_clock;
    using Ns=std::chrono::nanoseconds;
    using Time=std::chrono::time_point<Clock,Ns>;
    static Time now(){return std::chrono::time_point_cast<Ns>(Clock::now());}
    static constexpr std::uint64_t numerator(bool pal){return 228ull*(pal?313:262)*1000000000ull;}
    static constexpr std::uint64_t denominator(bool pal){return pal?3546893u:3579545u;}
    FramePacer(Time start,bool pal):deadline_(start),pal_(pal){}
    Time advance(Time current,bool pal){
        if(pal!=pal_){pal_=pal;deadline_=current;remainder_=0;}
        const auto total=numerator(pal_)+remainder_;
        const Ns interval(total/denominator(pal_));
        remainder_=total%denominator(pal_);
        deadline_+=interval;
        ++iterations_;
        if(current>deadline_){
            ++late_;
            const auto lag=current-deadline_;
            if(lag>maxLag_)maxLag_=lag;
            if(lag>2*interval){deadline_=current;remainder_=0;++rebases_;}
        }
        return deadline_;
    }
    std::uint64_t rebases()const{return rebases_;}
    std::uint64_t iterations()const{return iterations_;}
    std::uint64_t late()const{return late_;}
    Ns maxLag()const{return maxLag_;}
private:
    Time deadline_;bool pal_;std::uint64_t remainder_=0,rebases_=0,iterations_=0,late_=0;Ns maxLag_{};
};
