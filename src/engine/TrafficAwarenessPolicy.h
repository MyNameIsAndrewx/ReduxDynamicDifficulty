#pragma once
#include "TrafficAwarenessRules.h"

namespace rdd214 {

struct Config {
    bool enabled = false;
    bool observerOnly = true;
    bool enableRadius = false;
};

struct Decision {
    float original;
    float proposed;
    float applied;
    bool intervention;
};

inline Decision evaluate(
    float native,
    rdd::Mode mode,
    int rank,
    const Config& config,
    bool authorized,
    bool preview
) noexcept {

    Decision d{native,native,native,false};

    if(!config.enabled ||
       !config.enableRadius ||
       !authorized)
        return d;

    d.proposed = rdd213::proposed(
        native,mode,rank
    );

    if(config.observerOnly || preview)
        return d;

    if(d.proposed > native) {
        d.applied = d.proposed;
        d.intervention = true;
    }

    return d;
}

}
