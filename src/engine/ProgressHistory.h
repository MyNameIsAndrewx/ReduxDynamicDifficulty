#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace rdd233 {

class ProgressHistory {

    struct Sample {
        double time=0;
        float progress=0;
    };

    std::array<Sample,512> samples{};
    std::size_t first=0;
    std::size_t count=0;

    const Sample& at(std::size_t i) const noexcept {
        return samples[(first+i)%samples.size()];
    }

public:

    void reset() noexcept {
        first=0;
        count=0;
    }

    bool update(double now,float progress) noexcept {

        if(!std::isfinite(now) ||
           !std::isfinite(progress) ||
           progress<0.f ||
           progress>100.f) {
            reset();
            return false;
        }

        if(count) {

            const auto last=at(count-1);

            if(now<last.time ||
               now-last.time>1.5 ||
               progress<last.progress-0.25f) {

                reset();

            } else {

                if(now-last.time<0.25)
                    return true;

                if(progress<last.progress)
                    return false;
            }
        }

        if(count==samples.size()) {
            first=(first+1)%samples.size();
            --count;
        }

        samples[(first+count)%samples.size()] =
            {now,progress};

        ++count;

        return true;
    }

    bool gap(
        double now,
        float player,
        float rival,
        float& seconds
    ) const noexcept {

        seconds=0.f;

        if(count<3 ||
           !std::isfinite(now) ||
           !std::isfinite(player) ||
           !std::isfinite(rival) ||
           player<=rival ||
           player>=99.9f ||
           rival<0.f ||
           now-at(count-1).time>0.75 ||
           now<at(count-1).time)
            return false;

        // The rival is behind the oldest known player position.
        // Use the minimum defensible time gap.
        if(rival<at(0).progress) {

            const double lowerBound=
                now-at(0).time;

            if(lowerBound<1.5)
                return false;

            seconds=static_cast<float>(
                std::clamp(lowerBound,0.0,60.0)
            );

            return true;
        }

        for(std::size_t i=count-1;i>0;--i) {

            const auto& b=at(i);
            const auto& a=at(i-1);

            if(rival<a.progress ||
               rival>b.progress ||
               b.progress<=a.progress)
                continue;

            const double fraction=
                (rival-a.progress)/
                (b.progress-a.progress);

            const double crossing=
                a.time+(b.time-a.time)*fraction;

            seconds=static_cast<float>(
                std::clamp(now-crossing,0.0,60.0)
            );

            return true;
        }

        return false;
    }
};

}
