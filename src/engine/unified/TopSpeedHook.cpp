#include "AdaptiveRubberbandRules.h"
#include "ProgressHistory.h"
#include "ContinuousRubberbandRules.h"
#include <chrono>
// Prevent Windows min/max macro conflicts.
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "MinHook.h"
#include "NavigationConsistencyRules.h"
#include "ProgressiveRecoveryRules.h"
#include <array>
#include <chrono>
#include <mutex>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdint>
#include <array>
#include <vector>
#include <set>
#include <fstream>
#include <sstream>
#include <string>
#include <cmath>
#include <cstring>
#include "TopSpeedHookRules.h"
#include "DriveSpeedRules.h"
#include "AdaptiveDriveRules.h"
#include "TrafficAwarenessRules.h"
#include "TrafficAwarenessPolicy.h"
#include "TrafficAwarenessExperimental.h"
#include "NosAnalyticsRules.h"
#include "SkillRules.h"
#include "ShortcutChanceRules.h"
#pragma intrinsic(_AddressOfReturnAddress)
#include <atomic>
#include <mutex>
#include <intrin.h>
#pragma intrinsic(_ReturnAddress)
#include "core/Difficulty.h"
static_assert(sizeof(void*)==4);
namespace {

// V233 ARS telemetry declarations
std::atomic<unsigned> arsChecks{0};
std::atomic<unsigned> arsSamplerTicks{0};
std::atomic<unsigned> arsSamplerValid{0};
std::atomic<unsigned> arsSamplerRejected{0};
std::atomic<unsigned> arsSamplerRivals{0};
std::atomic<unsigned> arsSamplerBoosted{0};
std::atomic<unsigned> arsCacheHits{0};
std::atomic<unsigned> arsCacheMisses{0};
std::atomic<unsigned> arsCacheExpired{0};
std::atomic<unsigned> arsLockSkips{0};
std::atomic<unsigned> arsRejected{0};
std::atomic<unsigned> arsApplied{0};
std::atomic<unsigned> arsRecovering{0};
std::atomic<unsigned> arsResets{0};
std::atomic<unsigned> arsCapped{0};
std::atomic<float> arsLastGap{0.f};
std::atomic<float> arsLastBonus{0.f};
std::atomic<float> arsLastBefore{0.f};
std::atomic<float> arsLastAfter{0.f};


template<class T> bool rd(uint32_t a,T& v){SIZE_T n=0;return a>=0x10000 && a<=0xFFFFFFFFu-sizeof(T) && ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(a),&v,sizeof v,&n)&&n==sizeof v;}
struct Header{uint32_t data,cap,count;bool operator==(const Header&)const=default;};
struct Vehicle{uint32_t iv,kind;bool operator==(const Vehicle&)const=default;};
bool profile(uint8_t& rank,std::string& name){uint32_t db=0,p=0,q=0;uint8_t loaded=0;std::array<char,33> buf{};std::array<char,32> raw{};if(!rd(0x91CF90,db)||!rd(db+3,loaded)||loaded!=1||!rd(db+16,p)||!rd(p+176,rank)||rank<1||rank>15||!rd(p,raw)||!rd(db+16,q)||p!=q)return false;std::memcpy(buf.data(),raw.data(),32);name=buf.data();return true;}

constexpr uint32_t secondaryVT=0x892640, slot=0x8926B8, originalFn=0x4223E0;
using Accel=float(__thiscall*)(void*,float);
std::atomic<unsigned> calls{0},checked{0},owned{0},scaled{0},denied{0};
std::atomic<bool> ready{false};
rdd::Settings settings;
rdd::PlanCache cachedPlans;
bool autoCareer=false, autoSpeed=false;
std::atomic<unsigned> speedCalls{0},speedOwned{0},speedEligible{0},speedScaled{0},speedRejected{0};
std::atomic<float> accelOriginal{0},accelApplied{0};
std::atomic<float> speedOriginal{0},speedProposed{0};
// Read-only telemetry, sampled on an already validated racer callback.
std::atomic<unsigned> aiSamples{0},aiReadRejected{0};
std::atomic<float> driveCandidate{0},rawLimit{0},accelArgument{0};
std::atomic<uint32_t> accelCaller{0},speedCaller{0};
void sampleAI(uint32_t self,float at,uint32_t caller) noexcept {
 float drive=0,limit=0;
 if(!rd(self+0x38,drive)||!rd(self+0x6ec,limit)||!std::isfinite(drive)||!std::isfinite(limit)||!std::isfinite(at)){++aiReadRejected;return;}
 driveCandidate.store(drive);rawLimit.store(limit);accelArgument.store(at);accelCaller.store(caller);++aiSamples;
}
constexpr uint32_t speedSlot=0x8926B4, speedFn=0x431D60;
using Speed=float(__thiscall*)(void*);
std::atomic<unsigned> careerCalls{0},contextRejected{0};
struct Context { uint32_t status=0,mode=0,kind=0,params=0,flow=0; bool operator==(const Context&)const=default; };
bool snapshot(Context& c) noexcept {
 if(!rd(0x925E90,c.flow)||!rd(0x91E000,c.status)||c.status<0x10000||c.status>0xffffd000u)return false;
 return rd(c.status+0x1960,c.mode)&&rd(c.status+0x1964,c.kind)&&rd(c.status+0x1968,c.params);
}
bool career(Context& c) noexcept {
 Context b{};return snapshot(c)&&snapshot(b)&&c==b&&rdd07::careerAllowed(c.flow,c.mode,c.kind,c.params);
}
// Validate membership, class, primary and secondary vtables. No game object writes.
bool owner(uint32_t self) noexcept {
 if(self<0x1004c||self>0xfffff800u)return false;
 uint32_t vt=0,primary=0,flow=0;
 if(!rd(0x925E90,flow)||flow!=6||!rd(self,vt)||vt!=secondaryVT||!rd(self-0x4c,primary)||primary!=0x892720)return false;
 Header a{},b{};if(!rd(0x92CD1C,a)||a.cap>65536||a.count>a.cap||a.count>512||a.data<0x10000||a.data%4||a.data>0xffffffffu-a.count*4)return false;
 unsigned matches=0;uint32_t matchIndex=0,matchIv=0;
 for(uint32_t i=0;i<a.count;++i){uint32_t iv=0,ivvt=0,k=0,member=0;
 if(!rd(a.data+i*4,iv)||iv<0x100acu||iv>0xfffffe00u||!rd(iv,ivvt)||ivvt!=0x8AA828||!rd(iv+0x94,k)||k>6||!rd(iv-0xAC+0x100,member))return false;
 if(member==self){if(k!=3)return false;++matches;matchIndex=i;matchIv=iv;}}
 uint32_t iv=0,k=0,member=0;
 return matches==1&&rd(0x92CD1C,b)&&a==b&&rd(a.data+matchIndex*4,iv)&&iv==matchIv&&rd(iv+0x94,k)&&k==3&&rd(iv-0xAC+0x100,member)&&member==self&&rd(0x925E90,flow)&&flow==6;
}
// v0.16.0: observe the input byte used by the original DoNOS routine.
constexpr uint32_t nosSlot=0x892670,nosFn=0x414DB0;
using Nos=void(__thiscall*)(void*);
bool nosEnabled=false,nosInstalled=false,nosPidEnabled=false,nosDirectEnabled=false;
std::atomic<unsigned> nosCalls{0},nosRejected{0},nosSkipped{0};
std::mutex nosMutex;rdd160::Counts nosCounts;uint32_t nosActor=0;uint8_t nosLast=0;
rdd160::SampleCounts nosPid; unsigned nosPidRejected=0;
// Only decode a verified trivial GetControls accessor (lea eax,[ecx+offset]; ret).
// Do not call unknown virtual functions or assume an input object layout.
bool nosRead(uint32_t self,uint32_t& input,uint8_t& state) noexcept {
 uint32_t vt=0,fn=0,again=0;std::array<uint8_t,7> b{};
 if(!rd(self+0x94,input)||input<0x10000||input>0xfffff000u||!rd(input,vt)||vt<0x800000||vt>0x900000||!rd(vt+8,fn)||fn<0x400000||fn>0x880000||!rd(fn,b))return false;
 int32_t off=0;
 if(b[0]==0x8d&&b[1]==0x41&&b[3]==0xc3)off=static_cast<int8_t>(b[2]);
 else if(b[0]==0x8d&&b[1]==0x81&&b[6]==0xc3)std::memcpy(&off,b.data()+2,4);
 else return false;
 if(off < -512 || off > 2048)return false;
 return rd(static_cast<uint32_t>(input+off+0x21),state)&&state<=1&&rd(self+0x94,again)&&again==input;
}
void __fastcall nosHook(void* self,void*){
 if(!ready.load(std::memory_order_acquire)||!nosEnabled){reinterpret_cast<Nos>(nosFn)(self);return;}
 ++nosCalls; auto a=static_cast<uint32_t>(reinterpret_cast<uintptr_t>(self));
 Context c{};uint32_t input=0;uint8_t before=0;bool eligible=false,read=false;
 try {uint8_t rank=0;std::string name;eligible=career(c)&&owner(a)&&profile(rank,name)&&cachedPlans.get(rank,name,true).active;if(eligible)read=nosRead(a,input,before);}catch(...){eligible=false;}
 reinterpret_cast<Nos>(nosFn)(self);
 if(!eligible){++nosSkipped;return;}
 uint32_t afterInput=0;uint8_t after=0;Context end{};
 if(!read||!career(end)||!(end==c)||!owner(a)||!nosRead(a,afterInput,after)||input!=afterInput){++nosRejected;return;}
 std::lock_guard<std::mutex> lock(nosMutex);nosCounts.observe(before,after);nosActor=a;nosLast=after;
}
bool installNos(){
 const std::array<uint8_t,13> expected{0x83,0xec,0x28,0x53,0x56,0x8b,0xf1,0x8b,0x8e,0x94,0,0,0};
 std::array<uint8_t,13> actual{};uint32_t current=0;
 if(!rd(nosFn,actual)||actual!=expected||!rd(nosSlot,current)||current!=nosFn)return false;
 DWORD old=0,tmp=0;if(!VirtualProtect(reinterpret_cast<void*>(nosSlot),4,PAGE_READWRITE,&old))return false;
 LONG replacement=static_cast<LONG>(reinterpret_cast<uintptr_t>(&nosHook));
 LONG before=InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(nosSlot),replacement,static_cast<LONG>(nosFn));
 bool restored=VirtualProtect(reinterpret_cast<void*>(nosSlot),4,old,&tmp)!=0;
 if(!restored&&static_cast<uint32_t>(before)==nosFn){InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(nosSlot),static_cast<LONG>(nosFn),replacement);VirtualProtect(reinterpret_cast<void*>(nosSlot),4,old,&tmp);}
 return restored&&static_cast<uint32_t>(before)==nosFn;
}
void sampleNosPid(uint32_t self,const Context& c){
 if(!nosPidEnabled)return;
 uint32_t input=0;uint8_t state=0;Context end{};
 bool ok=nosRead(self,input,state)&&career(end)&&end==c;
 std::lock_guard<std::mutex> lock(nosMutex);
 if(!ok){++nosPidRejected;nosPid.reset();return;}
 nosPid.observe(self,input,c.params,state);
}
void nosTick(std::ostream& log){
 std::lock_guard<std::mutex> lock(nosMutex);
 log<<" nosInstalled="<<nosInstalled<<" nosEnabled="<<nosEnabled<<" nosCalls="<<nosCalls.load()<<" nosSkipped="<<nosSkipped.load()<<" nosRejected="<<nosRejected.load()<<" nosSamples="<<nosCounts.samples<<" nosRequested="<<nosCounts.requested<<" nosActivations="<<nosCounts.activations<<" nosDeactivations="<<nosCounts.deactivations<<" nosActor=0x"<<std::hex<<nosActor<<std::dec<<" nosLast="<<unsigned(nosLast)
 <<" nosPidEnabled="<<nosPidEnabled<<" nosDirectEnabled="<<nosDirectEnabled<<" nosPidSamples="<<nosPid.counts.samples<<" nosPidRequested="<<nosPid.counts.requested<<" nosPidActivations="<<nosPid.counts.activations<<" nosPidDeactivations="<<nosPid.counts.deactivations<<" nosPidRejected="<<nosPidRejected<<" nosPidActiveRatio="<<(nosPid.counts.samples?double(nosPid.counts.requested)/nosPid.counts.samples:0.0);
}

// v0.15.8: observe only after the original virtual driving update.
constexpr uint32_t pidSlot=0x892764,pidFn=0x408690;
using Driving=void(__thiscall*)(void*,float);
bool pidInstalled=false,pidEnabled=false;
std::atomic<unsigned> pidCalls{0},pidEligible{0},pidRejected{0};
struct PidSample {uint32_t actor=0; float dt=0,body=0,heading=0,velocity=0,desired=0,throttle=0;std::array<float,3> weights{};};
std::mutex pidMutex;
PidSample pidLast{};unsigned pidSamples=0;
double headingAbsSum=0,velocityAbsSum=0;float headingAbsPeak=0;unsigned throttleFull=0,brakeFull=0;
bool assistEnabled=false;

// V212: read-only traffic avoidance research.
std::atomic<unsigned> itaSamples{0};
std::atomic<unsigned> itaRejected{0};
std::atomic<float> itaRadius{0};
std::atomic<float> itaRadiusMin{100000.f};
std::atomic<float> itaRadiusMax{0};

rdd214::Config itaConfig{};

constexpr uint32_t itaSlot=0x8926B0;
constexpr uint32_t itaFn=0x431C30;

using ITASetter=void(__thiscall*)(void*,float);

std::atomic<bool> itaInstalled{false};
std::atomic<bool> itaAttempted{false};
std::atomic<unsigned> itaDeferredAttempts{0};
std::atomic<unsigned> itaDeferredFailures{0};

std::atomic<unsigned> itaSetterCalls{0};
std::atomic<unsigned> itaSetterEligible{0};
std::atomic<unsigned> itaSetterRejected{0};
std::atomic<unsigned> itaInterventions{0};

std::atomic<float> itaNativeInput{0};
std::atomic<float> itaAppliedOutput{0};

std::atomic<unsigned> itaProposals{0};
std::atomic<float> itaProposed{0};
std::atomic<float> itaFactor{1};
std::atomic<float> itaIncreaseMax{0};



// v0.16.2.2: read-only recovery analytics.
bool recoveryAnalytics=true;

// v0.16.2.3: temporal recovery detection.
bool temporalRecoveryEnabled=true;

// v0.16.2.5: experimental native recovery.
bool recoveryAssistanceEnabled=false;

std::atomic<unsigned> recoveryRequests{0};
std::atomic<unsigned> recoveryIssued{0};
std::atomic<unsigned> recoveryDenied{0};
std::atomic<unsigned> recoveryCooldownSkips{0};

std::atomic<float> recoveryLastDuration{0};

std::atomic<unsigned> recoveryVerified{0};
std::atomic<unsigned> recoveryUnverified{0};
std::atomic<unsigned> recoveryPolicyRank{0};

std::atomic<float> recoveryPolicyCooldown{0};
std::atomic<float> recoveryPolicyDuration{0};

float recoveryReverseDuration(rdd::Mode mode) {
    switch(mode) {
        case rdd::Mode::Easy: return .8f;
        case rdd::Mode::Normal: return 1.f;
        case rdd::Mode::Hard: return 1.2f;
        case rdd::Mode::Nightmare: return 1.4f;
        case rdd::Mode::Impossible: return 1.6f;
        default: return 0.f;
    }
}

float recoveryCooldown(rdd::Mode mode) {
    switch(mode) {
        case rdd::Mode::Easy: return 20.f;
        case rdd::Mode::Normal: return 15.f;
        case rdd::Mode::Hard: return 12.f;
        case rdd::Mode::Nightmare: return 10.f;
        case rdd::Mode::Impossible: return 8.f;
        default: return 0.f;
    }
}


// v0.16.2.4: independent recovery sampling.
std::atomic<unsigned> recoveryDispatches{0};
std::atomic<unsigned> recoveryPolls{0};
std::atomic<unsigned> recoveryPollRejected{0};
std::atomic<unsigned> temporalLongGaps{0};
std::atomic<unsigned> recoveryContextResets{0};

struct RecoveryPollTrack {
    uint32_t actor=0;
    unsigned calls=0;
};

std::array<RecoveryPollTrack,32> recoveryPollTracks{};
std::mutex recoveryPollMutex;

bool recoveryContextKnown=false;
Context recoveryLastContext{};

bool recoveryPollDue(uint32_t actor) {
    std::lock_guard<std::mutex> lock(
        recoveryPollMutex
    );

    RecoveryPollTrack* empty=nullptr;

    for(auto& item:recoveryPollTracks) {
        if(item.actor==actor)
            return (item.calls++ % 4)==0;

        if(!item.actor && !empty)
            empty=&item;
    }

    if(!empty)
        empty=&recoveryPollTracks[(actor>>4)%32];

    empty->actor=actor;
    empty->calls=1;

    return true;
}


std::atomic<unsigned> temporalSamples{0};
std::atomic<unsigned> temporalEpisodes{0};
std::atomic<unsigned> temporalConfirmed{0};
std::atomic<unsigned> temporalRecovered{0};
std::atomic<unsigned> temporalGapResets{0};
std::atomic<unsigned> temporalEvictions{0};

std::atomic<float> temporalLongest{0};
std::atomic<float> temporalCurrent{0};
std::atomic<float> temporalMaxGap{0};

using RecoveryClock = std::chrono::steady_clock;

struct RecoveryTrack {
    uint32_t actor=0;
    uint32_t vehicle=0;
    RecoveryClock::time_point last{};
    float elapsed=0.f;
    bool candidate=false;
    bool confirmed=false;
    bool assisted=false;
    RecoveryClock::time_point lastAssist{};
};

std::array<RecoveryTrack,32> recoveryTracks{};
std::mutex recoveryTrackMutex;

float recoveryThreshold(rdd::Mode mode) {
    switch(mode) {
        case rdd::Mode::Easy: return 6.f;
        case rdd::Mode::Normal: return 4.5f;
        case rdd::Mode::Hard: return 3.f;
        case rdd::Mode::Nightmare: return 2.f;
        case rdd::Mode::Impossible: return 1.5f;
        default: return 0.f;
    }
}

void temporalSample(
    uint32_t actor,
    uint32_t vehicle,
    bool valid,
    bool candidate,
    rdd::Mode mode
) {
    if(!temporalRecoveryEnabled)return;

    const float threshold=recoveryThreshold(mode);

    const auto now=RecoveryClock::now();

    std::lock_guard<std::mutex> guard(
        recoveryTrackMutex
    );

    RecoveryTrack* state=nullptr;
    RecoveryTrack* oldest=&recoveryTracks[0];

    for(auto& item:recoveryTracks) {
        if(item.actor==actor) {
            state=&item;
            break;
        }

        if(!item.actor && !state)
            state=&item;

        if(item.last<oldest->last)
            oldest=&item;
    }

    if(!valid || threshold<=0.f) {
        if(state && state->actor==actor)
            *state=RecoveryTrack{};
        return;
    }

    if(!state) {
        state=oldest;
        ++temporalEvictions;
    }

    ++temporalSamples;

    if(state->actor!=actor ||
       state->vehicle!=vehicle) {
        *state=RecoveryTrack{};
        state->actor=actor;
        state->vehicle=vehicle;
        state->last=now;
    }

    const float dt=
        std::chrono::duration<float>(
            now-state->last
        ).count();

    state->last=now;

    if(dt>temporalMaxGap.load())
        temporalMaxGap.store(dt);

    // Long gaps cannot prove continuous blockage.
    if(dt<0.f || dt>0.75f) {
        ++temporalLongGaps;
        if(state->candidate)
            ++temporalGapResets;

        state->elapsed=0.f;
        state->candidate=false;
        state->confirmed=false;
    }

    if(!candidate) {
        if(state->confirmed)
            ++temporalRecovered;

        state->elapsed=0.f;
        state->candidate=false;
        state->confirmed=false;
        temporalCurrent.store(0.f);
        return;
    }

    if(!state->candidate) {
        state->assisted=false;
        ++temporalEpisodes;
        state->candidate=true;
        state->elapsed=0.f;
    } else {
        state->elapsed+=dt;
    }

    temporalCurrent.store(state->elapsed);

    if(state->elapsed>temporalLongest.load())
        temporalLongest.store(state->elapsed);

    if(!state->confirmed &&
       state->elapsed>=threshold) {
        state->confirmed=true;
        ++temporalConfirmed;
    }
}


std::atomic<unsigned> recoverySamples{0};
std::atomic<unsigned> recoveryRejected{0};
std::atomic<unsigned> recoveryCandidates{0};
std::atomic<unsigned> recoveryReversing{0};
std::atomic<unsigned> recoveryStaging{0};
std::atomic<unsigned> recoveryForcedStop{0};

std::atomic<float> recoverySpeed{0};
std::atomic<float> recoveryAbsSpeed{0};
std::atomic<float> recoveryDesired{0};
std::atomic<float> recoveryThrottle{0};
std::atomic<float> recoveryReverseTimer{0};
std::atomic<uint32_t> recoveryActor{0};

bool reserveRecoveryAssistance(
    uint32_t actor,
    uint32_t vehicle,
    rdd::Mode mode
) {
    if(!recoveryAssistanceEnabled ||
       settings.preview ||
       !settings.enabled ||
       !autoCareer)
        return false;

    uint8_t rank=0;
    std::string name;

    if(!profile(rank,name) ||
       name.empty() ||
       settings.profile!=name ||
       !cachedPlans.get(rank,name,true).active)
        return false;

    const auto policy=rdd222::policy(mode,rank);

    if(!policy.enabled)
        return false;

    const float cooldown=policy.cooldown;

    recoveryPolicyRank.store(rank);
    recoveryPolicyCooldown.store(cooldown);

    if(cooldown<=0.f)
        return false;

    std::lock_guard<std::mutex> lock(
        recoveryTrackMutex
    );

    const auto now=RecoveryClock::now();

    for(auto& state:recoveryTracks) {
        if(state.actor!=actor ||
           state.vehicle!=vehicle ||
           !state.candidate ||
           !state.confirmed ||
           state.assisted)
            continue;

        if(state.lastAssist!=
           RecoveryClock::time_point{}) {

            const float elapsed=
                std::chrono::duration<float>(
                    now-state.lastAssist
                ).count();

            if(elapsed<cooldown) {
                ++recoveryCooldownSkips;
                return false;
            }
        }

        state.assisted=true;
        state.lastAssist=now;

        ++recoveryRequests;
        return true;
    }

    return false;
}

void recoverySample(
    uint32_t base,
    float throttle,
    const Context& context
) {
    if(!recoveryAnalytics)return;

    const uint32_t ai=base+0x4c;

    uint32_t iv=0,vt=0,kind=0,again=0;

    float speed=0,absolute=0;
    float desired=0,reverse=0;

    uint8_t staging=0,forced=0;

    Context end{};

    if(!owner(ai) ||
       !rd(ai-4,iv) ||
       iv<0x10000 ||
       iv>0xfffffe00u ||
       !rd(iv,vt) ||
       vt!=0x8AA828 ||
       !rd(iv+0x94,kind) ||
       kind!=3 ||
       !rd(iv+0x70,speed) ||
       !rd(iv+0x74,absolute) ||
       !rd(iv+0xb1,staging) ||
       !rd(iv+0xa8,forced) ||
       !rd(ai+0x38,desired) ||
       !rd(ai+0x48,reverse) ||
       !rd(ai-4,again) ||
       again!=iv ||
       !career(end) ||
       !(end==context) ||
       !owner(ai)) {
        ++recoveryRejected;
        temporalSample(
            base,0,false,false,settings.races
        );
        return;
    }

    if(!std::isfinite(speed) ||
       !std::isfinite(absolute) ||
       !std::isfinite(desired) ||
       !std::isfinite(reverse) ||
       !std::isfinite(throttle) ||
       absolute<0 ||
       absolute>250 ||
       std::abs(speed)>250 ||
       std::abs(reverse)>120 ||
       staging>1) {
        ++recoveryRejected;
        temporalSample(
            base,0,false,false,settings.races
        );
        return;
    }

    ++recoverySamples;

    recoveryActor.store(base);
    recoverySpeed.store(speed);
    recoveryAbsSpeed.store(absolute);
    recoveryDesired.store(desired);
    recoveryThrottle.store(throttle);
    recoveryReverseTimer.store(reverse);

    const bool stuckCandidate=
        !staging &&
        !forced &&
        reverse<=0.f &&
        absolute<1.5f &&
        desired>8.f &&
        throttle>.8f;

    temporalSample(
        base,iv,true,stuckCandidate,settings.races
    );

    if(staging){
        ++recoveryStaging;
        return;
    }

    if(forced){
        ++recoveryForcedStop;
        return;
    }

    if(reverse>0){
        ++recoveryReversing;
        return;
    }

    // Experimental candidate, not a confirmed blockage.
    if(absolute<1.5f &&
       desired>8.f &&
       throttle>.8f) {

        ++recoveryCandidates;

        if(!reserveRecoveryAssistance(
            base,iv,settings.races
        ))return;

        Context finalContext{};
        uint32_t currentVehicle=0;
        uint32_t currentTable=0;
        uint32_t reverseFn=0;
        uint8_t currentStaging=0;
        uint8_t currentForced=0;
        float currentSpeed=0;
        float currentReverse=0;

        uint8_t finalRank=0;
        std::string finalName;

        float currentThrottle=0.f;
        float currentDesired=0.f;
        uint32_t reverseComponent=0;

        if(settings.preview ||
           !settings.enabled ||
           !autoCareer ||
           !profile(finalRank,finalName) ||
           finalName.empty() ||
           settings.profile!=finalName ||
           !cachedPlans.get(
               finalRank,finalName,true
           ).active) {

            ++recoveryDenied;
            return;
        }

        const auto policy=
            rdd222::policy(settings.races,finalRank);

        const float duration=policy.duration;

        recoveryPolicyDuration.store(duration);

        if(!policy.enabled ||
           duration<=0.f ||
           settings.preview ||
           !rd(ai+0x88,reverseComponent) ||
           reverseComponent<0x10000 ||
           reverseComponent>0xffffff00u ||
           !rd(base+0x750,currentThrottle) ||
           !std::isfinite(currentThrottle) ||
           currentThrottle<=.8f ||
           !rd(ai+0x38,currentDesired) ||
           !std::isfinite(currentDesired) ||
           currentDesired<=8.f ||
           !career(finalContext) ||
           !(finalContext==context) ||
           !owner(ai) ||
           !rd(ai-4,currentVehicle) ||
           currentVehicle!=iv ||
           !rd(ai,currentTable) ||
           currentTable!=0x892640 ||
           !rd(currentTable+0x10,reverseFn) ||
           reverseFn!=0x4086E0 ||
           !rd(iv+0x74,currentSpeed) ||
           !std::isfinite(currentSpeed) ||
           currentSpeed<0.f ||
           currentSpeed>=1.5f ||
           !rd(iv+0xb1,currentStaging) ||
           currentStaging!=0 ||
           !rd(iv+0xa8,currentForced) ||
           currentForced!=0 ||
           !rd(ai+0x48,currentReverse) ||
           !std::isfinite(currentReverse) ||
           currentReverse>0.f) {

            ++recoveryDenied;
            return;
        }

        using ReverseOverride =
            void(__thiscall*)(void*,float);

        auto nativeReverse=
            reinterpret_cast<ReverseOverride>(
                static_cast<uintptr_t>(reverseFn)
            );

        nativeReverse(
            reinterpret_cast<void*>(
                static_cast<uintptr_t>(ai)
            ),
            duration
        );

        recoveryLastDuration.store(duration);
        ++recoveryIssued;

        float observedTimer=0.f;

        if(owner(ai) &&
           rd(ai+0x48,observedTimer) &&
           std::isfinite(observedTimer) &&
           std::abs(observedTimer-duration)<.05f) {

            ++recoveryVerified;

        } else {

            ++recoveryUnverified;
        }
    }
}

bool stabilityEnabled=false;
bool velocityBalanceEnabled=false;
std::atomic<unsigned> velocityChecks{0};
std::atomic<unsigned> velocityApplied{0};
std::atomic<unsigned> velocityRejected{0};
std::atomic<float> velocityBefore{0};
std::atomic<float> velocityAfter{0};
std::atomic<float> velocityLastError{0};
thread_local uint32_t drivingActor=0;
struct DrivingScope {uint32_t previous; explicit DrivingScope(uint32_t actor):previous(drivingActor){drivingActor=actor;} ~DrivingScope(){drivingActor=previous;}};
std::atomic<unsigned> assistApplied{0},assistChecks{0},assistOutside{0},assistMismatch{0},assistNoBoost{0},assistReadRejected{0},assistUnchanged{0};
std::atomic<float> assistBefore{0},assistAfter{0},assistHeading{0};
bool pidError(uint32_t base,uint32_t off,float& value){
 uint32_t ptr=0;return rd(base+off,ptr)&&ptr>=0x10000&&ptr<=0xffffff00u&&rd(ptr+0x7c,value)&&std::isfinite(value);
}
void resetRecoveryContext() {
    std::scoped_lock lock(
        recoveryTrackMutex,
        recoveryPollMutex
    );

    if(!recoveryContextKnown)return;

    recoveryTracks={};
    recoveryPollTracks={};
    recoveryContextKnown=false;
    temporalCurrent.store(0.f);
    ++recoveryContextResets;
}

void pollRecovery(uint32_t base,float dt) {
    if(!recoveryAnalytics)return;

    ++recoveryDispatches;

    if(!recoveryPollDue(base))return;

    ++recoveryPolls;

    Context c{};

    if(!career(c)) {
        resetRecoveryContext();
        return;
    }

    {
        std::scoped_lock lock(
            recoveryTrackMutex,
            recoveryPollMutex
        );

        if(!recoveryContextKnown ||
           !(recoveryLastContext==c)) {

            if(recoveryContextKnown)
                ++recoveryContextResets;

            recoveryTracks={};
            recoveryPollTracks={};
            temporalCurrent.store(0.f);
            recoveryLastContext=c;
            recoveryContextKnown=true;
        }
    }

    if(base<0x10000 ||
       base>0xfffff700u ||
       !owner(base+0x4c) ||
       !std::isfinite(dt) ||
       dt<=0.f || dt>1.f) {
        ++recoveryPollRejected;
        temporalSample(
            base,0,false,false,settings.races
        );
        return;
    }

    try {
        uint8_t rank=0;
        std::string name;
        float throttle=0.f;

        if(!profile(rank,name) ||
           !cachedPlans.get(rank,name,true).active ||
           !rd(base+0x750,throttle) ||
           !std::isfinite(throttle)) {
            ++recoveryPollRejected;
            temporalSample(
                base,0,false,false,settings.races
            );
            return;
        }

        recoverySample(base,throttle,c);

    } catch(...) {
        ++recoveryPollRejected;
        temporalSample(
            base,0,false,false,settings.races
        );
    }
}



void __fastcall itaHook(void* self,void*,float native) {

    float output=native;

    if(ready.load(std::memory_order_acquire)) {

        ++itaSetterCalls;

        try {
            Context c{},end{};
            uint8_t rank=0;
            std::string name;

            const auto actor=
                static_cast<uint32_t>(
                    reinterpret_cast<uintptr_t>(self)
                );

            const bool authorized=
                reinterpret_cast<uintptr_t>(
                    _ReturnAddress()
                )==0x428C1E &&
                itaInstalled.load(
                    std::memory_order_acquire
                ) &&
                itaConfig.enabled &&
                itaConfig.enableRadius &&
                autoCareer &&
                career(c) &&
                owner(actor) &&
                profile(rank,name) &&
                settings.enabled &&
                settings.profile==name &&
                cachedPlans.get(rank,name,true).active &&
                career(end) &&
                end==c &&
                owner(actor);

            if(authorized &&
               std::isfinite(native) &&
               native>=30.f &&
               native<=80.f) {

                ++itaSetterEligible;

                const auto decision=rdd215::evaluate(
                    native,settings.races,rank,
                    itaConfig,true,settings.preview
                );

                output=native;

                Context finalContext{};
                uint8_t finalRank=0;
                std::string finalName;

                if(decision.intervention &&
                   career(finalContext) &&
                   finalContext==c &&
                   owner(actor) &&
                   profile(finalRank,finalName) &&
                   finalRank==rank &&
                   finalName==name) {

                    // V219: preserve the native radius.
                    // Avoid inconsistent navigation inputs.
                    output=native;
                }

                itaNativeInput.store(native);
                itaAppliedOutput.store(output);
                itaProposed.store(decision.proposed);

                if(decision.proposed>native)
                    ++itaProposals;

                itaFactor.store(
                    static_cast<float>(
                        rdd213::factor(settings.races,rank)
                    )
                );

                if(output>native) {

                    ++itaInterventions;

                    const float increase=output-native;

                    float peak=itaIncreaseMax.load();

                    while(increase>peak &&
                          !itaIncreaseMax.compare_exchange_weak(
                              peak,increase
                          )) {}
                }

            } else {
                ++itaSetterRejected;
            }

        } catch(...) {
            output=native;
            ++itaSetterRejected;
        }
    }

    reinterpret_cast<ITASetter>(itaFn)(self,output);
}

std::atomic<unsigned> navCalls{0};
std::atomic<unsigned> navEligible{0};
std::atomic<unsigned> navInterventions{0};
std::atomic<unsigned> navRejected{0};

std::atomic<float> navNative{0};
std::atomic<float> navApplied{0};

using NativeInterpolator =
    float(__thiscall*)(void*,float);

float __stdcall adjustNavigation(
    uint32_t action,
    float native
) {
    ++navCalls;

    if(!ready.load(std::memory_order_acquire))
        return native;

    try {
        Context c{}, end{};

        uint32_t actor=0;
        uint8_t rank=0;
        std::string name;

        if(!itaInstalled.load() ||
           !itaConfig.enabled ||
           !itaConfig.enableRadius ||
           !autoCareer ||
           !settings.enabled ||
           !career(c) ||
           !rd(action+0x40,actor) ||
           !owner(actor) ||
           !profile(rank,name) ||
           settings.profile!=name ||
           !cachedPlans.get(rank,name,true).active ||
           !career(end) ||
           end!=c ||
           !owner(actor)) {

            ++navRejected;
            return native;
        }

        ++navEligible;

        const float output=rdd219::apply(
            native,
            settings.races,
            rank,
            true,
            settings.preview ||
            itaConfig.observerOnly
        );

        navNative.store(native);
        navApplied.store(output);

        if(output>native)
            ++navInterventions;

        return output;

    } catch(...) {
        ++navRejected;
        return native;
    }
}


// V219.1: coordinated function detour.

NativeInterpolator navOriginal=nullptr;

float __fastcall navigationHook(
    void* self,
    void*,
    float input
) {
    const uintptr_t caller =
        reinterpret_cast<uintptr_t>(_ReturnAddress());

    uint32_t action=0;

    // Capture the race-action register before calling
    // any additional C++ functions.
    __asm {
        mov action, esi
    }

    const float native=navOriginal(self,input);

    // Ignore all unrelated uses of the interpolator.
    if(caller!=0x428BFE)
        return native;

    return adjustNavigation(action,native);
}


constexpr uint32_t lookSlot=0x892680;
constexpr uint32_t lookFn=0x4087A0;

using LookAheadFn=float(__thiscall*)(void*);

std::atomic<bool> lookInstalled{false};

std::atomic<unsigned> lookCalls{0};
std::atomic<unsigned> lookEligible{0};
std::atomic<unsigned> lookRejected{0};
std::atomic<unsigned> lookSaturated{0};

std::atomic<float> lookMin{15.f};
std::atomic<float> lookMax{0.f};
std::atomic<float> lookTotal{0.f};
std::atomic<float> lookLast{0.f};

std::atomic<uint32_t> lookCaller{0};

float __fastcall lookAheadHook(void* self,void*) {

    const uint32_t caller=static_cast<uint32_t>(
        reinterpret_cast<uintptr_t>(_ReturnAddress())
    );

    const float native=
        reinterpret_cast<LookAheadFn>(lookFn)(self);

    ++lookCalls;

    if(!ready.load(std::memory_order_acquire))
        return native;

    try {

        Context c{},end{};
        uint8_t rank=0;
        std::string name;

        const uint32_t actor=static_cast<uint32_t>(
            reinterpret_cast<uintptr_t>(self)
        );

        if(!lookInstalled.load() ||
           !itaConfig.enabled ||
           !autoCareer ||
           !settings.enabled ||
           !career(c) ||
           !owner(actor) ||
           !profile(rank,name) ||
           settings.profile!=name ||
           !cachedPlans.get(rank,name,true).active ||
           !career(end) ||
           end!=c ||
           !owner(actor) ||
           !std::isfinite(native) ||
           native<0.f ||
           native>15.001f) {

            ++lookRejected;
            return native;
        }

        ++lookEligible;

        lookLast.store(native);
        lookCaller.store(caller);

        if(native>=14.999f)
            ++lookSaturated;

        float previous=lookMin.load();

        while(native<previous &&
              !lookMin.compare_exchange_weak(
                  previous,native
              )) {}

        previous=lookMax.load();

        while(native>previous &&
              !lookMax.compare_exchange_weak(
                  previous,native
              )) {}

        previous=lookTotal.load();

        while(!lookTotal.compare_exchange_weak(
            previous,previous+native
        )) {}

    } catch(...) {
        ++lookRejected;
    }

    // Observer only: never alter the native output.
    return native;
}

bool installLookAhead() {

    const std::array<unsigned char,9> expected{
        0x83,0xec,0x10,
        0x8b,0x01,
        0x56,
        0xff,0x50,0x04
    };

    std::array<unsigned char,9> actual{};
    uint32_t current=0;

    if(!rd(lookFn,actual) ||
       actual!=expected ||
       !rd(lookSlot,current) ||
       current!=lookFn)
        return false;

    DWORD old=0,tmp=0;

    if(!VirtualProtect(
        reinterpret_cast<void*>(lookSlot),
        4,PAGE_READWRITE,&old
    )) return false;

    const LONG replacement=static_cast<LONG>(
        reinterpret_cast<uintptr_t>(&lookAheadHook)
    );

    const LONG before=InterlockedCompareExchange(
        reinterpret_cast<volatile LONG*>(lookSlot),
        replacement,
        static_cast<LONG>(lookFn)
    );

    const bool restored=VirtualProtect(
        reinterpret_cast<void*>(lookSlot),
        4,old,&tmp
    )!=0;

    if(!restored &&
       static_cast<uint32_t>(before)==lookFn) {

        InterlockedCompareExchange(
            reinterpret_cast<volatile LONG*>(lookSlot),
            static_cast<LONG>(lookFn),
            replacement
        );

        VirtualProtect(
            reinterpret_cast<void*>(lookSlot),
            4,old,&tmp
        );
    }

    return restored &&
           static_cast<uint32_t>(before)==lookFn;
}

bool installNavigationITA() {

    constexpr uint32_t site=0x428BF9;
    constexpr uint32_t target=0x6533B0;

    const std::array<unsigned char,5> expectedCall{
        0xe8,0xb2,0xa7,0x22,0x00
    };

    const std::array<unsigned char,8> expectedEntry{
        0x51,0xd9,0x44,0x24,
        0x08,0x56,0x8b,0xf1
    };

    std::array<unsigned char,5> actualCall{};
    std::array<unsigned char,8> actualEntry{};

    if(!rd(site,actualCall) ||
       actualCall!=expectedCall ||
       !rd(target,actualEntry) ||
       actualEntry!=expectedEntry)
        return false;

    const MH_STATUS init=MH_Initialize();

    if(init!=MH_OK &&
       init!=MH_ERROR_ALREADY_INITIALIZED)
        return false;

    void* address=reinterpret_cast<void*>(target);
    void* trampoline=nullptr;

    if(MH_CreateHook(
        address,
        reinterpret_cast<void*>(&navigationHook),
        &trampoline
    )!=MH_OK)
        return false;

    if(!trampoline) {
        MH_RemoveHook(address);
        return false;
    }

    navOriginal=
        reinterpret_cast<NativeInterpolator>(
            trampoline
        );

    if(MH_EnableHook(address)!=MH_OK) {

        MH_RemoveHook(address);
        navOriginal=nullptr;

        return false;
    }

    return true;
}

bool installITA() {

    const std::array<unsigned char,10> expected{
        0x8b,0x44,0x24,0x04,
        0x89,0x41,0x7c,
        0xc2,0x04,0x00
    };

    std::array<unsigned char,10> actual{};
    uint32_t current=0;

    const std::array<unsigned char,3> callerExpected{
        0xff,0x52,0x70
    };

    std::array<unsigned char,3> callerActual{};

    if(!rd(0x428C1B,callerActual) ||
       callerActual!=callerExpected)
        return false;

    if(!rd(itaFn,actual) ||
       actual!=expected ||
       !rd(itaSlot,current) ||
       current!=itaFn)
        return false;

    DWORD old=0,tmp=0;

    if(!VirtualProtect(
        reinterpret_cast<void*>(itaSlot),
        4,PAGE_READWRITE,&old
    ))return false;

    LONG replacement=static_cast<LONG>(
        reinterpret_cast<uintptr_t>(&itaHook)
    );

    LONG before=InterlockedCompareExchange(
        reinterpret_cast<volatile LONG*>(itaSlot),
        replacement,
        static_cast<LONG>(itaFn)
    );

    bool restored=VirtualProtect(
        reinterpret_cast<void*>(itaSlot),
        4,old,&tmp
    )!=0;

    if(!restored &&
       static_cast<uint32_t>(before)==itaFn) {

        InterlockedCompareExchange(
            reinterpret_cast<volatile LONG*>(itaSlot),
            static_cast<LONG>(itaFn),
            replacement
        );

        VirtualProtect(
            reinterpret_cast<void*>(itaSlot),
            4,old,&tmp
        );
    }

    return restored &&
        static_cast<uint32_t>(before)==itaFn;
}

void sampleITA(uint32_t base,const Context& context,int rank) {


    const uint32_t ai=base+0x4c;

    uint32_t table=0,setter=0;
    float radius=0.f;
    Context end{};

    if(!owner(ai) ||
       !rd(ai,table) ||
       table!=0x892640 ||
       !rd(table+0x70,setter) ||
       (setter!=itaFn &&
        !(itaInstalled &&
          setter==static_cast<uint32_t>(
              reinterpret_cast<uintptr_t>(&itaHook)
          ))) ||
       !rd(ai+0x7c,radius) ||
       !std::isfinite(radius) ||
       radius<0.f ||
       radius>10000.f ||
       !career(end) ||
       !(end==context) ||
       !owner(ai)) {

        ++itaRejected;
        return;
    }

    ++itaSamples;
    itaRadius.store(radius);

    if(!itaInstalled) {
    const auto decision=rdd214::evaluate(
        radius,settings.races,rank,
        itaConfig,true,true
    );

    const float proposed=decision.proposed;

    itaProposed.store(proposed);
    itaFactor.store(
        static_cast<float>(
            rdd213::factor(settings.races,rank)
        )
    );

    if(proposed>radius){
        ++itaProposals;

        const float increase=proposed-radius;
        float peak=itaIncreaseMax.load();

        while(increase>peak &&
              !itaIncreaseMax.compare_exchange_weak(
                  peak,increase
              )){}
    }


    }

    float lo=itaRadiusMin.load();
    while(radius<lo &&
          !itaRadiusMin.compare_exchange_weak(lo,radius)){}

    float hi=itaRadiusMax.load();
    while(radius>hi &&
          !itaRadiusMax.compare_exchange_weak(hi,radius)){}
}

void __fastcall pidHook(void* self,void*,float dt){

 {DrivingScope scope(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(self)));reinterpret_cast<Driving>(pidFn)(self,dt);}
 if(!ready.load(std::memory_order_acquire)||!pidEnabled)return;
 auto n=pidCalls.fetch_add(1,std::memory_order_relaxed);
 // Sample every 32 dispatches; no change to original calculations or game fields.
 pollRecovery(
     static_cast<uint32_t>(
         reinterpret_cast<uintptr_t>(self)
     ),dt
 );

 if(n%32)return;
 auto base=static_cast<uint32_t>(reinterpret_cast<uintptr_t>(self));
 Context c{};if(base<0x10000||base>0xfffff700u||!career(c)||!owner(base+0x4c)||!std::isfinite(dt)||dt<=0||dt>1){++pidRejected;return;}
 try{
  uint8_t rank=0;std::string name;if(!profile(rank,name)||!cachedPlans.get(rank,name,true).active){++pidRejected;return;}
  ++pidEligible;
   if(itaConfig.enabled &&
      itaConfig.enableRadius &&
      autoCareer &&
      settings.enabled &&
      !name.empty() &&
      settings.profile==name &&
      settings.races!=rdd::Mode::Original &&
      settings.races!=rdd::Mode::Custom) {

       Context verified{};

       if(career(verified) &&
          verified==c &&
          owner(base+0x4c)) {

           bool expected=false;

           if(itaAttempted.compare_exchange_strong(
               expected,true
           )) {
               ++itaDeferredAttempts;

               const bool installed=installNavigationITA();

               // V221: Look Ahead observer retired.

               itaInstalled.store(
                   installed,
                   std::memory_order_release
               );

               if(!installed)
                   ++itaDeferredFailures;
           }
       }
   }

   sampleITA(base,c,rank);

  if(nosPidEnabled)sampleNosPid(base+0x4c,c);
  PidSample a{};a.actor=base;a.dt=dt;uint32_t controller=0,again=0;
  if(!pidError(base,0x73c,a.body)||!pidError(base,0x740,a.heading)||!pidError(base,0x744,a.velocity)||!rd(base+0x754,a.desired)||!rd(base+0x750,a.throttle)||!rd(base+0x748,controller)||controller<0x10000||controller>0xffffff00u||!rd(controller+0x58,a.weights)||!rd(base+0x748,again)||again!=controller){++pidRejected;return;}
  if(!std::isfinite(a.desired)||!std::isfinite(a.throttle)){++pidRejected;return;}
  for(float w:a.weights)if(!std::isfinite(w)){++pidRejected;return;}
  Context end{};if(!career(end)||!(end==c)||!owner(base+0x4c)){++pidRejected;return;}
  
   std::lock_guard<std::mutex> lock(pidMutex);pidLast=a;++pidSamples;headingAbsSum+=std::abs(a.heading);velocityAbsSum+=std::abs(a.velocity);headingAbsPeak=std::max(headingAbsPeak,std::abs(a.heading));if(a.throttle>=.999f)++throttleFull;if(a.throttle<=-.999f)++brakeFull;
 }catch(...){++pidRejected;}
}
bool installPid(){
 const std::array<unsigned char,35> expected{0x56,0x57,0x8b,0x7c,0x24,0x0c,0x8b,0xf1,0x8b,0x06,0x57,0xff,0x50,0x38,0x8b,0x16,0x57,0x8b,0xce,0xff,0x52,0x3c,0x8b,0x06,0x57,0x8b,0xce,0xff,0x50,0x40,0x5f,0x5e,0xc2,0x04,0x00};
 std::array<unsigned char,35> actual{};uint32_t slotValue=0,steer=0,brake=0;
 if(!rd(pidFn,actual)||actual!=expected||!rd(pidSlot,slotValue)||slotValue!=pidFn||!rd(0x89275c,steer)||steer!=0x42a390||!rd(0x892760,brake)||brake!=0x42a0b0)return false;
 DWORD old=0,tmp=0;if(!VirtualProtect(reinterpret_cast<void*>(pidSlot),4,PAGE_READWRITE,&old))return false;
 LONG replacement=static_cast<LONG>(reinterpret_cast<uintptr_t>(&pidHook));
 LONG before=InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(pidSlot),replacement,static_cast<LONG>(pidFn));
 bool restored=VirtualProtect(reinterpret_cast<void*>(pidSlot),4,old,&tmp)!=0;
 if(!restored&&static_cast<uint32_t>(before)==pidFn){InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(pidSlot),static_cast<LONG>(pidFn),replacement);VirtualProtect(reinterpret_cast<void*>(pidSlot),4,old,&tmp);}
 return restored&&static_cast<uint32_t>(before)==pidFn;
}
void pidTick(std::ostream& log){

 log<<" itaAnalytics=1"
    <<" itaSamples="<<itaSamples.load()
    <<" itaRejected="<<itaRejected.load()
    <<" itaRadiusCandidate="<<itaRadius.load()
    <<" itaRadiusMin="<<(itaSamples.load()?itaRadiusMin.load():0.f)
    <<" itaRadiusMax="<<itaRadiusMax.load()
    <<" itaInterventions="<<itaInterventions.load()
    <<" itaObserverOnly="<<itaConfig.observerOnly
    <<" itaInstalled="<<itaInstalled.load()
    <<" itaDeferred=1"
    <<" itaDeferredAttempts="<<itaDeferredAttempts.load()
    <<" itaDeferredFailures="<<itaDeferredFailures.load()
    <<" itaForcedObserver=1"
    <<" itaActivePolicy=0"
    <<" itaNavigationResearch=0"
    <<" lookInstalled="<<lookInstalled.load()
    <<" lookObserverOnly=1"
    <<" lookCalls="<<lookCalls.load()
    <<" lookEligible="<<lookEligible.load()
    <<" lookRejected="<<lookRejected.load()
    <<" lookSaturated="<<lookSaturated.load()
    <<" lookMin="<<lookMin.load()
    <<" lookMax="<<lookMax.load()
    <<" lookLast="<<lookLast.load()
    <<" lookMean="<<(
        lookTotal.load()/
        static_cast<float>(
            (std::max)(1u,lookEligible.load())
        )
    )
    <<" lookCaller="<<lookCaller.load()
    <<" lookInterventions=0"
    <<" navDetour=1"
    <<" navCalls="<<navCalls.load()
    <<" navEligible="<<navEligible.load()
    <<" navRejected="<<navRejected.load()
    <<" navInterventions="<<navInterventions.load()
    <<" navNative="<<navNative.load()
    <<" navApplied="<<navApplied.load()
    <<" itaSetterCalls="<<itaSetterCalls.load()
    <<" itaSetterEligible="<<itaSetterEligible.load()
    <<" itaSetterRejected="<<itaSetterRejected.load()
    <<" itaNativeInput="<<itaNativeInput.load()
    <<" itaAppliedOutput="<<itaAppliedOutput.load()
    <<" itaProposals="<<itaProposals.load()
    <<" itaProposed="<<itaProposed.load()
    <<" itaFactor="<<itaFactor.load()
    <<" itaIncreaseMax="<<itaIncreaseMax.load();

 PidSample a{};unsigned samples=0,full=0,brake=0;double hsum=0,vsum=0;float peak=0;{std::lock_guard<std::mutex> lock(pidMutex);a=pidLast;samples=pidSamples;full=throttleFull;brake=brakeFull;hsum=headingAbsSum;vsum=velocityAbsSum;peak=headingAbsPeak;}
 
 {
    Context rbContext{},rbEnd{};

    uint32_t status=0,statusAgain=0;
    uint32_t skillEntries=0,spreadEntries=0;

    float integral=0.f;
    float derivative=0.f;
    float bonus=0.f;
    float average=0.f;

    const bool valid=
        career(rbContext) &&
        rd(0x91E000,status) &&
        status>=0x10000 &&
        status<=0xffffb000u &&
        rd(status+0x4494,integral) &&
        rd(status+0x4498,derivative) &&
        rd(status+0x449C,bonus) &&
        rd(status+0x44A0,average) &&
        rd(status+0x44A4,skillEntries) &&
        rd(status+0x44D4,spreadEntries) &&
        std::isfinite(integral) &&
        std::isfinite(derivative) &&
        std::isfinite(bonus) &&
        std::isfinite(average) &&
        skillEntries>=1 &&
        skillEntries<=11 &&
        spreadEntries>=1 &&
        spreadEntries<=11 &&
        rd(0x91E000,statusAgain) &&
        statusAgain==status &&
        career(rbEnd) &&
        rbEnd==rbContext;

    log<<" rbObserverOnly=1"
       <<" rbSampleValid="<<valid
       <<" rbIntegral="<<(valid?integral:0.f)
       <<" rbDerivative="<<(valid?derivative:0.f)
       <<" rbNativeBonus="<<(valid?bonus:0.f)
       <<" rbAverageCandidate="<<(valid?average:0.f)
       <<" rbSkillEntries="<<(valid?skillEntries:0)
       <<" rbSpreadEntries="<<(valid?spreadEntries:0)
       <<" rbInterventions=0";
 }

 
 {

    Context rc{},re{};
    uint32_t count=0,countAgain=0;
    float length=0.f;

    const bool valid=
        career(rc) &&
        rc.status>=0x10000 &&
        rc.status<=0xffffb000u &&
        rd(rc.status+0x1958,count) &&
        count>=2 &&
        count<=16 &&
        rd(rc.status+0x4484,length) &&
        std::isfinite(length) &&
        length>0.f &&
        rd(rc.status+0x1958,countAgain) &&
        countAgain==count &&
        career(re) &&
        re==rc;

    unsigned readableCount=0;
    unsigned validCount=0;
    unsigned mappedRivals=0;
    unsigned humanCandidates=0;
    unsigned directActors=0;
    unsigned directValid=0;
    unsigned directInside=0;
    unsigned directOutside=0;
    unsigned directHuman=0;
    unsigned directRivals=0;

    log<<" arsRosterValid="<<valid
       <<" arsRacerCount="<<(valid?count:0)
       <<" arsRaceLength="<<(valid?length:0.f)
       <<" arsInterventions="<<arsApplied.load()
       <<" arsChecks="<<arsChecks.load()
       <<" arsSamplerTicks="<<arsSamplerTicks.load()
       <<" arsSamplerValid="<<arsSamplerValid.load()
       <<" arsSamplerRejected="<<arsSamplerRejected.load()
       <<" arsSamplerRivals="<<arsSamplerRivals.load()
       <<" arsSamplerBoosted="<<arsSamplerBoosted.load()
       <<" arsCacheHits="<<arsCacheHits.load()
       <<" arsCacheMisses="<<arsCacheMisses.load()
       <<" arsCacheExpired="<<arsCacheExpired.load()
       <<" arsLockSkips="<<arsLockSkips.load()
       <<" arsRejected="<<arsRejected.load()
       <<" arsRecovering="<<arsRecovering.load()
       <<" arsResets="<<arsResets.load()
       <<" arsCapped="<<arsCapped.load()
       <<" arsLastGap="<<arsLastGap.load()
       <<" arsLastBonus="<<arsLastBonus.load()
       <<" arsLastBefore="<<arsLastBefore.load()
       <<" arsLastAfter="<<arsLastAfter.load();

    if(valid) {

        for(uint32_t i=0;i<count;++i) {

            const uint32_t record=
                rc.status+0x18+i*0x194;

            uint32_t handle=0,index=0,ranking=0;
            uint32_t character=0;
            float progress=0.f;
            uint8_t finished=0;

            unsigned mask=0;

            if(rd(record,handle))mask|=1;
            if(rd(record+4,character))mask|=2;
            if(rd(record+0x0c,index))mask|=4;
            if(rd(record+0x10,ranking))mask|=8;
            if(rd(record+0x18,progress))mask|=16;
            if(rd(record+0x21,finished))mask|=32;

            const bool readable=mask==63;

            if(readable)++readableCount;

            const bool accepted=
                readable &&
                handle!=0 &&
                index==i &&
                std::isfinite(progress) &&
                progress>=0.f &&
                progress<=100.1f;

            if(accepted)++validCount;

            log<<" arsR"<<i<<"Mask="<<mask
               <<" arsR"<<i<<"Valid="<<accepted
               <<" arsR"<<i<<"Handle="<<handle
               <<" arsR"<<i<<"Character="<<character
               <<" arsR"<<i<<"Index="<<index
               <<" arsR"<<i<<"Rank="<<ranking
               <<" arsR"<<i<<"Progress="<<progress
               <<" arsR"<<i<<"FinishedRaw="
               <<static_cast<unsigned>(finished);
        }

        Header h{},again{};

        if(rd(0x92CD1C,h) &&
           h.cap<=65536 &&
           h.count<=h.cap &&
           h.count<=512 &&
           h.data>=0x10000 &&
           h.data%4==0 &&
           h.data<=0xffffffffu-h.count*4) {

            for(uint32_t j=0;j<h.count;++j) {

                uint32_t iv=0,vt=0,kind=0,ai=0;

                if(!rd(h.data+j*4,iv) ||
                   iv<0x100acu ||
                   iv>0xfffffe00u ||
                   !rd(iv,vt) ||
                   vt!=0x8AA828 ||
                   !rd(iv+0x94,kind) ||
                   !rd(iv-0xac+0x100,ai) ||
                   ai<0x1004c ||
                   ai>0xfffff800u)
                    continue;

                uint32_t primary=0,secondary=0;

                if(!rd(ai-0x4c,primary) ||
                   !rd(ai,secondary))
                    continue;

                const bool rival=
                    primary==0x892720 &&
                    secondary==0x892640 &&
                    kind==3;

                const bool human=
                    primary==0x892AD0;

                if(!rival&&!human)
                    continue;


                if(rival&&!owner(ai))
                    continue;

                const unsigned slot=directActors++;

                uint32_t directRecord=0;
                uint32_t directRecordAgain=0;
                uint32_t directHandle=0;
                uint32_t directIndex=0xffffffffu;
                uint32_t directCharacter=0;
                float directProgress=0.f;

                Context directEnd{};

                const bool pointerReadable=
                    rd(ai+0x758,directRecord);

                const bool pointerValid=
                    pointerReadable &&
                    directRecord>=0x10000 &&
                    directRecord<=0xfffffe00u &&
                    directRecord%4==0;

                const uint32_t tableFirst=
                    rc.status+0x18;

                const bool inside=
                    pointerValid &&
                    directRecord>=tableFirst &&
                    directRecord-tableFirst<count*0x194 &&
                    (directRecord-tableFirst)%0x194==0;

                unsigned directMask=0;

                if(pointerValid) {

                    if(rd(directRecord,directHandle))
                        directMask|=1;

                    if(rd(directRecord+4,directCharacter))
                        directMask|=2;

                    if(rd(directRecord+0x0c,directIndex))
                        directMask|=4;

                    if(rd(directRecord+0x18,directProgress))
                        directMask|=8;
                }

                const bool acceptedDirect=
                    pointerValid &&
                    directMask==15 &&
                    directHandle!=0 &&
                    directIndex<count &&
                    std::isfinite(directProgress) &&
                    directProgress>=0.f &&
                    directProgress<=100.1f &&
                    rd(ai+0x758,directRecordAgain) &&
                    directRecordAgain==directRecord &&
                    career(directEnd) &&
                    directEnd==rc &&
                    (!rival||owner(ai));

                if(acceptedDirect) {

                    ++directValid;

                    if(inside)
                        ++directInside;
                    else
                        ++directOutside;

                    if(rival)
                        ++directRivals;
                    else
                        ++directHuman;
                }

                log<<" arsD"<<slot<<"Type="
                   <<(human?2:1)
                   <<" arsD"<<slot<<"Kind="<<kind
                   <<" arsD"<<slot<<"Actor="<<ai
                   <<" arsD"<<slot<<"Vehicle="<<iv
                   <<" arsD"<<slot<<"Record="<<directRecord
                   <<" arsD"<<slot<<"Mask="<<directMask
                   <<" arsD"<<slot<<"Handle="<<directHandle
                   <<" arsD"<<slot<<"Character="
                   <<directCharacter
                   <<" arsD"<<slot<<"Index="<<directIndex
                   <<" arsD"<<slot<<"Progress="
                   <<directProgress
                   <<" arsD"<<slot<<"Inside="<<inside
                   <<" arsD"<<slot<<"Valid="
                   <<acceptedDirect;

                uint32_t record=0,recordAgain=0;

                if(!rd(ai+0x758,record))
                    continue;

                const uint32_t first=
                    rc.status+0x18;

                if(record<first)
                    continue;

                const uint32_t difference=
                    record-first;

                if(difference%0x194)
                    continue;

                const uint32_t index=
                    difference/0x194;

                if(index>=count)
                    continue;

                uint32_t recordIndex=0,handle=0;
                float progress=0.f;
                Context finish{};

                if(!rd(record,handle) ||
                   !handle ||
                   !rd(record+0x0c,recordIndex) ||
                   recordIndex!=index ||
                   !rd(record+0x18,progress) ||
                   !std::isfinite(progress) ||
                   progress<0.f ||
                   progress>100.1f ||
                   !rd(ai+0x758,recordAgain) ||
                   recordAgain!=record ||
                   !career(finish) ||
                   !(finish==rc))
                    continue;

                if(rival) {
                    if(!owner(ai))
                        continue;

                    ++mappedRivals;
                }

                if(human)
                    ++humanCandidates;

                log<<" arsMap"<<index<<"Type="
                   <<(human?2:1)
                   <<" arsMap"<<index<<"Kind="<<kind
                   <<" arsMap"<<index<<"Actor="<<ai
                   <<" arsMap"<<index<<"Progress="
                   <<progress;
            }

            log<<" arsRegistryStable="
               <<(rd(0x92CD1C,again)&&again==h);
        }
    }

    log<<" arsReadableCount="<<readableCount
       <<" arsValidCount="<<validCount
       <<" arsMappedRivals="<<mappedRivals
       <<" arsHumanCandidates="<<humanCandidates
       <<" arsDirectActors="<<directActors
       <<" arsDirectValid="<<directValid
       <<" arsDirectInside="<<directInside
       <<" arsDirectOutside="<<directOutside
       <<" arsDirectHuman="<<directHuman
       <<" arsDirectRivals="<<directRivals;
 }

  log<<" recoveryDispatches="<<recoveryDispatches.load()
      <<" recoveryPolls="<<recoveryPolls.load()
      <<" recoveryPollRejected="<<recoveryPollRejected.load()
      <<" temporalLongGaps="<<temporalLongGaps.load()
      <<" recoveryContextResets="<<recoveryContextResets.load();

  log<<" recoveryAssistance="<<recoveryAssistanceEnabled
      <<" recoveryRequests="<<recoveryRequests.load()
      <<" recoveryIssued="<<recoveryIssued.load()
      <<" recoveryDenied="<<recoveryDenied.load()
      <<" recoveryCooldownSkips="<<recoveryCooldownSkips.load()
      <<" recoveryLastDuration="<<recoveryLastDuration.load()
    <<" recoveryVerified="<<recoveryVerified.load()
    <<" recoveryUnverified="<<recoveryUnverified.load()
    <<" recoveryPolicyRank="<<recoveryPolicyRank.load()
    <<" recoveryPolicyDuration="<<recoveryPolicyDuration.load()
    <<" recoveryPolicyCooldown="<<recoveryPolicyCooldown.load();

  log<<" temporalRecovery="<<temporalRecoveryEnabled
      <<" temporalSamples="<<temporalSamples.load()
      <<" temporalEpisodes="<<temporalEpisodes.load()
      <<" temporalConfirmed="<<temporalConfirmed.load()
      <<" temporalRecovered="<<temporalRecovered.load()
      <<" temporalGapResets="<<temporalGapResets.load()
      <<" temporalEvictions="<<temporalEvictions.load()
      <<" temporalLongest="<<temporalLongest.load()
      <<" temporalCurrent="<<temporalCurrent.load()
      <<" temporalMaxGap="<<temporalMaxGap.load();

  log<<" recoveryAnalytics="<<recoveryAnalytics
      <<" recoverySamples="<<recoverySamples.load()
      <<" recoveryRejected="<<recoveryRejected.load()
      <<" recoveryCandidates="<<recoveryCandidates.load()
      <<" recoveryReversing="<<recoveryReversing.load()
      <<" recoveryStaging="<<recoveryStaging.load()
      <<" recoveryForcedStop="<<recoveryForcedStop.load()
      <<" recoveryActor=0x"<<std::hex
      <<recoveryActor.load()<<std::dec
      <<" recoverySpeed="<<recoverySpeed.load()
      <<" recoveryAbsSpeed="<<recoveryAbsSpeed.load()
      <<" recoveryDesired="<<recoveryDesired.load()
      <<" recoveryThrottle="<<recoveryThrottle.load()
      <<" recoveryReverseTimer="<<recoveryReverseTimer.load();

  log<<" stabilityEnabled="<<stabilityEnabled
     <<" velocityBalanceEnabled="<<velocityBalanceEnabled
     <<" velocityChecks="<<velocityChecks.load()
     <<" velocityApplied="<<velocityApplied.load()
     <<" velocityRejected="<<velocityRejected.load()
     <<" velocityBefore="<<velocityBefore.load()
     <<" velocityAfter="<<velocityAfter.load()
     <<" velocityLastError="<<velocityLastError.load();
 log<<" pidInstalled="<<pidInstalled<<" pidEnabled="<<pidEnabled<<" pidCalls="<<pidCalls.load()<<" pidEligible="<<pidEligible.load()<<" pidRejected="<<pidRejected.load()<<" pidSamples="<<samples<<" pidActor=0x"<<std::hex<<a.actor<<std::dec<<" pidDt="<<a.dt<<" bodyError="<<a.body<<" headingError="<<a.heading<<" velocityError="<<a.velocity<<" prevDesiredSpeed="<<a.desired<<" throttleBrake="<<a.throttle<<" steeringWeight0="<<a.weights[0]<<" steeringWeight1="<<a.weights[1]<<" steeringWeight2="<<a.weights[2]<<" headingAbsMean="<<(samples?hsum/samples:0)<<" headingAbsPeak="<<peak<<" velocityAbsMean="<<(samples?vsum/samples:0)<<" throttleFullSamples="<<full<<" brakeFullSamples="<<brake<<" assistEnabled="<<assistEnabled<<" assistApplied="<<assistApplied.load()<<" assistBefore="<<assistBefore.load()<<" assistAfter="<<assistAfter.load()<<" assistHeading="<<assistHeading.load()<<" assistChecks="<<assistChecks.load()<<" assistOutside="<<assistOutside.load()<<" assistMismatch="<<assistMismatch.load()<<" assistNoBoost="<<assistNoBoost.load()<<" assistReadRejected="<<assistReadRejected.load()<<" assistUnchanged="<<assistUnchanged.load();
}
float __fastcall hook(void* self,void*,float at){
 const auto caller=static_cast<uint32_t>(reinterpret_cast<uintptr_t>(_ReturnAddress()));
 float value=reinterpret_cast<Accel>(originalFn)(self,at);
 if(!ready.load(std::memory_order_acquire))return value;
 auto count=calls.fetch_add(1,std::memory_order_relaxed);
 Context context{};
 bool authorized=career(context);
 if(authorized)careerCalls.fetch_add(1,std::memory_order_relaxed);
 else contextRejected.fetch_add(1,std::memory_order_relaxed);
 bool active=authorized&&autoCareer&&!settings.preview;
 if(!active && (count%128)!=0)return value;
 checked.fetch_add(1,std::memory_order_relaxed);
 if(!owner(reinterpret_cast<uint32_t>(self))){denied.fetch_add(1,std::memory_order_relaxed);return value;}
 owned.fetch_add(1,std::memory_order_relaxed);
 if(!active)return value;
 try{uint8_t rank=0;std::string name;if(!profile(rank,name)||!settings.enabled||settings.profile!=name||settings.races==rdd::Mode::Original)return value;
 auto p=cachedPlans.get(rank,name,true);if(!p.active||p.preview)return value;
 Context finalContext{};if(!career(finalContext)||!(finalContext==context))return value;
 if((count%32)==0)sampleAI(reinterpret_cast<uint32_t>(self),at,caller);
 float result=rdd07::scale(value,p.acceleration,true);if(result!=value){accelOriginal.store(value);accelApplied.store(result);}if(result!=value)scaled.fetch_add(1,std::memory_order_relaxed);return result;}catch(...){return value;}
}
float __fastcall speedHook(void* self,void*) {
 const auto caller=static_cast<uint32_t>(reinterpret_cast<uintptr_t>(_ReturnAddress()));
 float value=reinterpret_cast<Speed>(speedFn)(self);
 if(!ready.load(std::memory_order_acquire))return value;
 speedCalls.fetch_add(1,std::memory_order_relaxed);
 Context c{};
 if(!career(c)||!owner(reinterpret_cast<uint32_t>(self))){++speedRejected;return value;}
 ++speedOwned;
 try {
  uint8_t rank=0;std::string name;
  if(!profile(rank,name)||!settings.enabled||settings.profile!=name||settings.races==rdd::Mode::Original)return value;
  auto p=cachedPlans.get(rank,name,true);if(!p.active)return value;
  Context end{};if(!career(end)||!(end==c))return value;
  if(!rdd09::validSpeed(value,p.topSpeed))return value;
  ++speedEligible;
  float proposed=rdd09::scaleSpeed(value,p.topSpeed,true);
  speedOriginal.store(value);speedProposed.store(proposed);
  if(!autoSpeed||!autoCareer||settings.preview)return value;
  if(proposed!=value){++speedScaled;speedCaller.store(caller);}
  return proposed;
 }catch(...){return value;}
}
// Read-only getter intervention: never writes the scaled value back to the object.
constexpr uint32_t driveSlot=0x892674,driveFn=0x431C70,driveSetSlot=0x892678,driveSetFn=0x431C80;
using Drive=float(__thiscall*)(void*);
bool driveEnabled=false,driveInstalled=false;
std::atomic<unsigned> driveCalls{0},driveEligible{0},driveScaled{0},driveRejected{0};
std::atomic<float> driveOriginal{0},driveProposed{0};
std::atomic<float> driveLastAppliedInput{0},driveLastAppliedOutput{0};
std::atomic<unsigned> driveUnchanged{0};

// V233: Individual adaptive rubberband.

std::mutex arsMutex;

struct ARSCacheEntry {

    uint32_t actor=0;
    uint32_t record=0;
    uint32_t handle=0;

    double updated=-1.0;

    float gap=0.f;
    float bonus=0.f;
    float targetBonus=0.f;
    double lastReliable=-1.0;
};

std::array<ARSCacheEntry,16> arsCache{};


rdd233::ProgressHistory arsHistory;

Context arsContext{};

bool arsContextKnown=false;

uint32_t arsPlayerAI=0;
uint32_t arsPlayerRecord=0;
uint32_t arsPlayerVehicle=0;
uint32_t arsPlayerHandle=0;

double arsLastScan=-1.0;
double arsLastCall=-1.0;
float arsPreviousProgress=-1.f;
unsigned arsSampleRank=0;













void resetARS() noexcept {

    arsHistory.reset();

    for(auto& entry:arsCache)
        entry=ARSCacheEntry{};

    arsContextKnown=false;

    arsPlayerAI=0;
    arsPlayerRecord=0;
    arsPlayerVehicle=0;
    arsPlayerHandle=0;

    arsLastScan=-1.0;
    arsLastCall=-1.0;
    arsPreviousProgress=-1.f;
    arsSampleRank=0;

    ++arsResets;
}

bool findARSPlayer(
    uint32_t& actor,
    uint32_t& record,
    uint32_t& vehicle,
    uint32_t& handle
) noexcept {

    Header h{},again{};

    if(!rd(0x92CD1C,h) ||
       h.cap>65536 ||
       h.count>h.cap ||
       h.count>512 ||
       h.data<0x10000 ||
       h.data%4 ||
       h.data>0xffffffffu-h.count*4)
        return false;

    unsigned matches=0;

    for(uint32_t i=0;i<h.count;++i) {

        uint32_t iv=0,vt=0,kind=0;
        uint32_t ai=0,primary=0;

        if(!rd(h.data+i*4,iv) ||
           iv<0x100acu ||
           iv>0xfffffe00u ||
           !rd(iv,vt) ||
           vt!=0x8AA828 ||
           !rd(iv+0x94,kind))
            continue;

        if(kind!=0)
            continue;

        if(!rd(iv-0xac+0x100,ai) ||
           ai<0x1004c ||
           ai>0xfffff800u ||
           !rd(ai-0x4c,primary) ||
           primary!=0x892AD0)
            continue;

        uint32_t rec=0,index=0,id=0;

        if(!rd(ai+0x758,rec) ||
           rec<0x10000 ||
           rec>0xfffffe00u ||
           rec%4 ||
           !rd(rec+0x0c,index) ||
           index!=0 ||
           !rd(rec,id) ||
           !id)
            continue;

        actor=ai;
        record=rec;
        vehicle=iv;
        handle=id;

        ++matches;
    }

    return matches==1 &&
           rd(0x92CD1C,again) &&
           again==h;
}


// V236: sampling independent from Drive Hook.

double arsClock236() noexcept {

    return std::chrono::duration<double>(
        std::chrono::steady_clock::now()
            .time_since_epoch()
    ).count();
}

void invalidateARS236() noexcept {

    if(arsContextKnown)
        resetARS();

    arsSamplerRivals.store(0);
    arsSamplerBoosted.store(0);
}

void sampleARS236() {

    if(!ready.load(std::memory_order_acquire))
        return;

    ++arsSamplerTicks;

    std::unique_lock<std::mutex> lock(
        arsMutex,
        std::try_to_lock
    );

    if(!lock.owns_lock()) {
        ++arsLockSkips;
        return;
    }

    Context c{},end{};

    uint8_t rank=0;
    std::string name;

    if(!autoCareer ||
       !settings.enabled ||
       settings.preview ||
       !career(c) ||
       !profile(rank,name) ||
       settings.profile!=name ||
       rdd226::maximumBonus(
           settings.races,rank
       )<=0.f) {

        invalidateARS236();
        return;
    }

    const double now=arsClock236();

    uint32_t playerAI=0;
    uint32_t playerRec=0;
    uint32_t playerVehicle=0;
    uint32_t playerHandle=0;

    uint32_t count=0;

    float player=0.f;

    if(!findARSPlayer(
           playerAI,
           playerRec,
           playerVehicle,
           playerHandle
       ) ||
       !rd(c.status+0x1958,count) ||
       count<2 || count>16 ||
       !rd(playerRec+0x18,player) ||
       !std::isfinite(player) ||
       player<0.f ||
       player>100.f ||
       !career(end) ||
       end!=c) {

        ++arsSamplerRejected;
        invalidateARS236();
        return;
    }

    if(!arsContextKnown ||
       arsContext!=c ||
       arsSampleRank!=rank ||
       arsPlayerAI!=playerAI ||
       arsPlayerRecord!=playerRec ||
       arsPlayerVehicle!=playerVehicle ||
       arsPlayerHandle!=playerHandle ||
       arsLastScan<0.0 ||
       now<arsLastScan ||
       now-arsLastScan>1.5 ||
       (arsPreviousProgress>=0.f &&
        player<arsPreviousProgress-0.25f)) {

        resetARS();

        arsContext=c;
        arsContextKnown=true;
        arsSampleRank=rank;

        arsPlayerAI=playerAI;
        arsPlayerRecord=playerRec;
        arsPlayerVehicle=playerVehicle;
        arsPlayerHandle=playerHandle;
    }

    arsLastScan=now;

    if(!arsHistory.update(now,player)) {

        ++arsSamplerRejected;
        invalidateARS236();
        return;
    }

    arsPreviousProgress=player;

    Header h{},again{};

    if(!rd(0x92CD1C,h) ||
       h.cap>65536 ||
       h.count>h.cap ||
       h.count>512 ||
       h.data<0x10000 ||
       h.data%4 ||
       h.data>0xffffffffu-h.count*4) {

        ++arsSamplerRejected;
        invalidateARS236();
        return;
    }

    std::array<bool,16> seen{};

    unsigned rivals=0;
    unsigned boosted=0;

    const float maximum=
        rdd226::maximumBonus(
            settings.races,rank
        );

    for(uint32_t j=0;j<h.count;++j) {

        uint32_t iv=0,vt=0,kind=0;
        uint32_t ai=0,primary=0,secondary=0;

        if(!rd(h.data+j*4,iv) ||
           iv<0x100acu ||
           iv>0xfffffe00u ||
           !rd(iv,vt) ||
           vt!=0x8AA828 ||
           !rd(iv+0x94,kind) ||
           kind!=3 ||
           !rd(iv-0xac+0x100,ai) ||
           ai<0x1004c ||
           ai>0xfffff800u ||
           !rd(ai-0x4c,primary) ||
           primary!=0x892720 ||
           !rd(ai,secondary) ||
           secondary!=0x892640)
            continue;

        uint32_t rec=0,index=0,id=0;
        uint32_t recAgain=0;

        float rival=0.f;
        float reverse=0.f;
        float speed=0.f;

        if(!rd(ai+0x758,rec) ||
           rec<0x10000 ||
           rec>0xfffffe00u ||
           rec%4 ||
           !rd(rec+0x0c,index) ||
           index==0 ||
           index>=count ||
           rec!=playerRec+index*0x194 ||
           !rd(rec,id) ||
           !id ||
           id==playerHandle ||
           !rd(rec+0x18,rival) ||
           !std::isfinite(rival) ||
           rival<0.f ||
           rival>100.f ||
           !rd(ai+0x758,recAgain) ||
           recAgain!=rec ||
           !rd(ai+0x48,reverse) ||
           !rd(iv+0x74,speed) ||
           !std::isfinite(reverse) ||
           !std::isfinite(speed))
            continue;

        if(seen[index]) {

            ++arsSamplerRejected;
            invalidateARS236();
            return;
        }

        seen[index]=true;
        ++rivals;

        auto& entry=arsCache[index];

        if(entry.actor!=ai ||
           entry.record!=rec ||
           entry.handle!=id ||
           entry.updated<0.0 ||
           now<entry.updated ||
           now-entry.updated>1.0) {

            entry=ARSCacheEntry{};

            entry.actor=ai;
            entry.record=rec;
            entry.handle=id;
        }

        const float dt=
            entry.updated<0.0?
            0.25f:
            static_cast<float>(
                now-entry.updated
            );

        entry.updated=now;

        if(player<2.f ||
           player>=99.9f ||
           rival>=99.9f ||
           rival>=player ||
           reverse>0.f ||
           speed<1.5f) {

            entry.bonus=0.f;
            entry.targetBonus=0.f;
            entry.gap=0.f;
            entry.lastReliable=-1.0;

            continue;
        }

        float gap=0.f;

        if(arsHistory.gap(
            now,player,rival,gap
        )) {

            entry.gap=gap;
            entry.lastReliable=now;

            entry.targetBonus=rdd226::bonus(
                settings.races,
                rank,
                gap,
                true,
                false,
                false
            );

        } else {

            entry.targetBonus=0.f;
        }

        if(entry.lastReliable<0.0 ||
           now-entry.lastReliable>0.75) {

            entry.bonus=0.f;

        } else {

            entry.bonus=rdd235::smoothBonus(
                entry.bonus,
                entry.targetBonus,
                maximum,
                dt
            );
        }

        if(entry.bonus>0.f)
            ++boosted;
    }

    uint32_t playerAgain=0;
    uint32_t handleAgain=0;

    if(!rd(0x92CD1C,again) ||
       again!=h ||
       !rd(playerAI+0x758,playerAgain) ||
       playerAgain!=playerRec ||
       !rd(playerRec,handleAgain) ||
       handleAgain!=playerHandle ||
       !career(end) ||
       end!=c) {

        ++arsSamplerRejected;
        invalidateARS236();
        return;
    }

    for(unsigned i=1;i<arsCache.size();++i) {

        if(!seen[i])
            arsCache[i]=ARSCacheEntry{};
    }

    arsSamplerRivals.store(rivals);
    arsSamplerBoosted.store(boosted);

    ++arsSamplerValid;
}


// V236: consume the independently calculated cache.

float adaptiveRubberband(
    uint32_t ai,
    const Context& context,
    unsigned rank,
    float native,
    float proposed,
    float limit
) {

    ++arsChecks;

    if(!std::isfinite(native) ||
       !std::isfinite(proposed) ||
       !std::isfinite(limit) ||
       native<=0.f ||
       proposed<native ||
       limit<=0.f ||
       settings.preview ||
       !autoCareer)
        return proposed;

    const float maximum=
        rdd226::maximumBonus(
            settings.races,rank
        );

    if(maximum<=0.f)
        return proposed;

    ARSCacheEntry candidate{};

    uint32_t playerRec=0;
    uint32_t playerAI=0;
    uint32_t playerHandle=0;

    {
        std::unique_lock<std::mutex> lock(
            arsMutex,
            std::try_to_lock
        );

        if(!lock.owns_lock()) {

            ++arsLockSkips;
            return proposed;
        }

        if(!arsContextKnown ||
           arsContext!=context ||
           arsSampleRank!=rank) {

            ++arsCacheMisses;
            return proposed;
        }

        for(const auto& entry:arsCache) {

            if(entry.actor==ai) {

                candidate=entry;
                break;
            }
        }

        playerRec=arsPlayerRecord;
        playerAI=arsPlayerAI;
        playerHandle=arsPlayerHandle;
    }

    if(!candidate.actor) {

        ++arsCacheMisses;
        return proposed;
    }

    const double now=arsClock236();

    if(candidate.updated<0.0 ||
       now<candidate.updated ||
       now-candidate.updated>0.75 ||
       candidate.lastReliable<0.0 ||
       now-candidate.lastReliable>0.75) {

        ++arsCacheExpired;
        return proposed;
    }

    ++arsCacheHits;

    const float bonus=
        std::clamp(
            candidate.bonus,
            0.f,
            maximum
        );

    if(bonus<=0.f)
        return proposed;

    uint32_t iv=0,vt=0,kind=0;
    uint32_t rec=0,id=0;
    uint32_t currentPlayerRec=0;
    uint32_t currentPlayerHandle=0;

    float reverse=0.f;
    float speed=0.f;
    float player=0.f;
    float rival=0.f;

    Context end{};

    if(!rd(ai-4,iv) ||
       iv<0x10000 ||
       iv>0xffffff00u ||
       !rd(iv,vt) ||
       vt!=0x8AA828 ||
       !rd(iv+0x94,kind) ||
       kind!=3 ||
       !rd(ai+0x758,rec) ||
       rec!=candidate.record ||
       !rd(rec,id) ||
       id!=candidate.handle ||
       !rd(ai+0x48,reverse) ||
       !rd(iv+0x74,speed) ||
       !std::isfinite(reverse) ||
       !std::isfinite(speed) ||
       !rd(playerAI+0x758,currentPlayerRec) ||
       currentPlayerRec!=playerRec ||
       !rd(playerRec,currentPlayerHandle) ||
       currentPlayerHandle!=playerHandle ||
       !rd(playerRec+0x18,player) ||
       !rd(rec+0x18,rival) ||
       !std::isfinite(player) ||
       !std::isfinite(rival) ||
       player<0.f ||
       player>100.f ||
       rival<0.f ||
       rival>100.f ||
       !career(end) ||
       end!=context) {

        ++arsRejected;
        return proposed;
    }

    if(reverse>0.f || speed<1.5f) {

        ++arsRecovering;
        return proposed;
    }

    if(player<2.f ||
       player>=99.9f ||
       rival>=99.9f ||
       rival>=player)
        return proposed;

    const float requested=
        proposed*(1.f+bonus);

    const float adjusted=
        std::max(
            proposed,
            std::min(limit,requested)
        );

    arsLastGap.store(candidate.gap);
    arsLastBonus.store(bonus);
    arsLastBefore.store(proposed);
    arsLastAfter.store(adjusted);

    if(adjusted<requested)
        ++arsCapped;

    if(adjusted>proposed)
        ++arsApplied;

    return adjusted;
}

float __fastcall driveHook(void* self,void*) {
 float value=reinterpret_cast<Drive>(driveFn)(self);
 if(!ready.load(std::memory_order_acquire))return value;
 ++driveCalls;
 Context c{};if(!career(c)||!owner(reinterpret_cast<uint32_t>(self))){++driveRejected;return value;}
 try {
  uint8_t rank=0;std::string name;
  if(!profile(rank,name)||!settings.enabled||settings.profile!=name)return value;
  auto p=cachedPlans.get(rank,name,true);if(!p.active)return value;
  Context end{};if(!career(end)||!(end==c))return value;
  float raw=0;if(!rd(reinterpret_cast<uint32_t>(self)+0x6ec,raw)||!rdd09::validSpeed(raw,p.topSpeed))return value;
  float limit=rdd09::scaleSpeed(raw,p.topSpeed,autoSpeed&&autoCareer&&!settings.preview);
  float proposed=rdd153::proposed(value,rdd153::factor(settings.races,rank),limit);
  ++driveEligible;driveOriginal.store(value);driveProposed.store(proposed);
  if(!driveInstalled||!driveEnabled||!autoCareer||settings.preview)return value;
  // V237: ARS application suspended.

  // Read the current error from the already verified racer, even outside OnDriving.
  if(assistEnabled&&pidInstalled&&rdd159::strength(settings.races)>0.f){
   ++assistChecks;
   const auto base=static_cast<uint32_t>(reinterpret_cast<uintptr_t>(self))-0x4c;
   if(!drivingActor)++assistOutside;
   if(drivingActor&&drivingActor!=base)++assistMismatch;
   else if(!(proposed>value&&value>0))++assistNoBoost;
   else {
    float heading=0;uint32_t ptr=0,again=0;Context finalContext{};
    if(!rd(base+0x740,ptr)||ptr<0x10000||ptr>0xffffff00u||!rd(ptr+0x7c,heading)||!std::isfinite(heading)||std::abs(heading)>2.f||!rd(base+0x740,again)||again!=ptr||!career(finalContext)||!(finalContext==c)||!owner(base+0x4c))++assistReadRejected;
    else {
     float adjusted=rdd159::assist(value,proposed,heading,settings.races,stabilityEnabled);
     if(adjusted!=proposed){assistBefore.store(proposed);assistAfter.store(adjusted);assistHeading.store(heading);++assistApplied;proposed=adjusted;}
     else ++assistUnchanged;

      if(velocityBalanceEnabled &&
         (!drivingActor || drivingActor==base) &&
         proposed>value) {

       ++velocityChecks;
       float error=0;
       Context verified{};

       if(pidError(base,0x744,error) &&
          std::abs(error)<=100.f &&
          career(verified) &&
          verified==c &&
          owner(base+0x4c)) {

        float balanced=rdd162::velocityBalance(
            value,proposed,error,settings.races);

        velocityLastError.store(error);

        if(balanced!=proposed){
         velocityBefore.store(proposed);
         velocityAfter.store(balanced);
         ++velocityApplied;
         proposed=balanced;
        }

       }else ++velocityRejected;
      }
    }
   }
  }
  if(proposed!=value){driveLastAppliedInput.store(value);driveLastAppliedOutput.store(proposed);++driveScaled;}else ++driveUnchanged;
  return proposed;
 }catch(...){return value;}
}
bool installDrive(){
 const std::array<unsigned char,4> getSig{0xd9,0x41,0x38,0xc3};
 const std::array<unsigned char,10> setSig{0x8b,0x44,0x24,0x04,0x89,0x41,0x38,0xc2,0x04,0x00};
 std::array<unsigned char,4> g{};std::array<unsigned char,10> t{};uint32_t a=0,b=0;
 if(!rd(driveFn,g)||g!=getSig||!rd(driveSetFn,t)||t!=setSig||!rd(driveSlot,a)||a!=driveFn||!rd(driveSetSlot,b)||b!=driveSetFn)return false;
 DWORD old=0,ignored=0;if(!VirtualProtect(reinterpret_cast<void*>(driveSlot),4,PAGE_READWRITE,&old))return false;
 LONG replacement=static_cast<LONG>(reinterpret_cast<uintptr_t>(&driveHook));
 LONG before=InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(driveSlot),replacement,static_cast<LONG>(driveFn));
 bool restored=VirtualProtect(reinterpret_cast<void*>(driveSlot),4,old,&ignored)!=0;
 if(!restored&&static_cast<uint32_t>(before)==driveFn){InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(driveSlot),static_cast<LONG>(driveFn),replacement);VirtualProtect(reinterpret_cast<void*>(driveSlot),4,old,&ignored);}
 return restored&&static_cast<uint32_t>(before)==driveFn;
}
// Separate getter hooks; no writes to skill/glue fields or global constants.
constexpr uint32_t skillSlot=0x89270C, shortcutSlot=0x892710, skillFn=0x409340, shortcutFn=0x4333F0;
bool skillEnabled=false,skillInstalled=false,shortcutInstalled=false;
float skillLo=0,skillHi=0;
struct SkillStats {std::atomic<unsigned> calls{0},eligible{0},scaled{0},rejected{0};std::atomic<float> input{0},output{0},observed{0},returned{0};std::atomic<unsigned> unchanged{0},bypassed{0};std::atomic<uint32_t> caller{0};};
SkillStats skillStats,shortcutStats;
float skillCommon(void* self,uint32_t fn,SkillStats& stats,bool installed,uint32_t caller){
 float value=reinterpret_cast<Speed>(fn)(self);
 if(!ready.load(std::memory_order_acquire))return value;
 ++stats.calls;
 Context c{};if(!career(c)||!owner(reinterpret_cast<uint32_t>(self))){++stats.rejected;return value;}
 try{
  uint8_t rank=0;std::string name;if(!profile(rank,name))return value;
  auto p=cachedPlans.get(rank,name,true);if(!p.active)return value;
  Context end{};if(!career(end)||!(end==c))return value;
  float result=rdd155::proposed(value,rdd155::floorFraction(settings.races,rank),skillLo,skillHi);
  if(!std::isfinite(value)||value<skillLo||value>skillHi){++stats.rejected;return value;}
  ++stats.eligible;
  stats.observed.store(value);stats.caller.store(caller);
  if(!installed||!skillEnabled||!autoCareer||settings.preview){stats.returned.store(value);++stats.bypassed;return value;}
  stats.returned.store(result);if(result==value)++stats.unchanged;
  if(result!=value){stats.input.store(value);stats.output.store(result);++stats.scaled;}
  return result;
 }catch(...){return value;}
}
float __fastcall skillHook(void* self,void*){return skillCommon(self,skillFn,skillStats,skillInstalled,static_cast<uint32_t>(reinterpret_cast<uintptr_t>(_ReturnAddress())));}
// Scope the attribute read to the same thread and stack frame as a verified racer query.
constexpr uint32_t chanceSite=0x76FFC0, chanceFn=0x764DB0;
struct ChanceToken {uint32_t self=0,frame=0;Context context{};};
thread_local ChanceToken chanceToken{};
thread_local float chanceValue=0;
bool chanceInstalled=false,chanceEnabled=false;
std::atomic<unsigned> chanceCalls{0},chanceEligible{0},chanceScaled{0},chanceDisabled{0},chanceRejected{0};
std::atomic<float> chanceMin{0},chanceMax{0},chanceReturned{0};
float __fastcall shortcutHook(void* self,void*){
 const auto caller=static_cast<uint32_t>(reinterpret_cast<uintptr_t>(_ReturnAddress()));
 const auto frame=static_cast<uint32_t>(reinterpret_cast<uintptr_t>(_AddressOfReturnAddress()));
 chanceToken={};
 float value=skillCommon(self,shortcutFn,shortcutStats,shortcutInstalled,caller);
 if(caller==0x76FF98&&chanceInstalled&&ready.load(std::memory_order_acquire)){
  Context c{};if(career(c)&&owner(reinterpret_cast<uint32_t>(self)))chanceToken={reinterpret_cast<uint32_t>(self),frame,c};
 }
 return value;
}
using ChanceGetter=float*(__thiscall*)(void*);
float* __fastcall chanceHook(void* self,void*){
 const auto frame=static_cast<uint32_t>(reinterpret_cast<uintptr_t>(_AddressOfReturnAddress()));
 const auto caller=static_cast<uint32_t>(reinterpret_cast<uintptr_t>(_ReturnAddress()));
 const auto token=chanceToken;chanceToken={};
 float* original=reinterpret_cast<ChanceGetter>(chanceFn)(self);
 if(!ready.load(std::memory_order_acquire))return original;
 ++chanceCalls;
 Context c{};
 if(caller!=0x76FFC5||!token.self||token.frame!=frame||!career(c)||!(c==token.context)||!owner(token.self)){++chanceRejected;return original;}
 try{
  uint8_t rank=0;std::string name;if(!profile(rank,name)||!settings.enabled||settings.profile!=name||!cachedPlans.get(rank,name,true).active)return original;
  float lo=0,hi=0; // caller's local at ESP+18h before CALL; return-address slot is 4 bytes lower.
  if(!rd(frame+0x1c,lo)||!rd(reinterpret_cast<uint32_t>(original),hi)||!std::isfinite(lo)||!std::isfinite(hi)||lo<0||hi<0||lo>100||hi>100||rdd157::normalize(lo)>rdd157::normalize(hi)){++chanceRejected;return original;}
  ++chanceEligible;chanceMin.store(lo);chanceMax.store(hi);chanceReturned.store(hi);
  if(hi==0){++chanceDisabled;return original;}
  if(!chanceEnabled||!autoCareer||settings.preview)return original;
  float proposed=rdd157::proposed(lo,hi,rdd157::factor(settings.races));
  Context end{};if(!career(end)||!(end==c))return original;
  if(proposed==hi)return original;
  chanceValue=proposed;chanceReturned.store(proposed);++chanceScaled;return &chanceValue;
 }catch(...){return original;}
}
bool installChance(){
 // Check the exact call and the subsequent immediate pointer dereference.
 const std::array<unsigned char,46> prefix{0xff,0x92,0xd0,0x00,0x00,0x00,0xd9,0x5c,0x24,0x10,0xeb,0x08,0xc7,0x44,0x24,0x10,0x00,0x00,0x00,0x00,0x56,0x8b,0xcb,0xe8,0x92,0xb3,0xe8,0xff,0x8d,0x70,0x04,0x8b,0xce,0xe8,0x18,0x4e,0xff,0xff,0x8b,0x00,0x8b,0xce,0x89,0x44,0x24,0x18};
 std::array<unsigned char,46> prefixActual{};
 const std::array<unsigned char,15> expected{0xe8,0xeb,0x4d,0xff,0xff,0xd9,0x44,0x24,0x18,0xd8,0x1d,0x6c,0x09,0x89,0x00};
 const std::array<unsigned char,27> getter{0x6a,0x00,0x68,0x11,0xba,0xfa,0x16,0xe8,0x54,0xfa,0xce,0xff,0x85,0xc0,0x75,0x0a,0x6a,0x04,0xe8,0xe9,0x1b,0xec,0xff,0x83,0xc4,0x04,0xc3};
 std::array<unsigned char,15> actual{};std::array<unsigned char,27> g{};uint32_t flow=99;float unit=0;
 if(!shortcutInstalled||!rd(0x76ff92,prefixActual)||prefixActual!=prefix||!rd(chanceSite,actual)||actual!=expected||!rd(chanceFn,g)||g!=getter||!rd(0x890dc4,unit)||unit!=.01f||!rd(0x925E90,flow)||flow!=0)return false;
 DWORD old=0,tmp=0;if(!VirtualProtect(reinterpret_cast<void*>(chanceSite),5,PAGE_EXECUTE_READWRITE,&old))return false;
 uint32_t rel=static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&chanceHook))-(chanceSite+5);
 std::memcpy(reinterpret_cast<void*>(chanceSite+1),&rel,4);FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void*>(chanceSite),5);
 if(!VirtualProtect(reinterpret_cast<void*>(chanceSite),5,old,&tmp)){std::memcpy(reinterpret_cast<void*>(chanceSite),expected.data(),5);FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void*>(chanceSite),5);VirtualProtect(reinterpret_cast<void*>(chanceSite),5,old,&tmp);return false;}
 return true;
}
bool installSkillSlot(uint32_t address,uint32_t fn,uint8_t field,uintptr_t hookAddress){
 // Exact full function from supplied disassembly (including both clamp branches).
 const std::array<unsigned char,66> expected{0x51,0xd9,0x81,field,0x07,0x00,0x00,0xd8,0x81,0x5c,0x07,0x00,0x00,0xd9,0x14,0x24,0xd8,0x1d,0x68,0x09,0x89,0x00,0xdf,0xe0,0xf6,0xc4,0x41,0x75,0x1d,0xd9,0x04,0x24,0xd9,0x05,0x6c,0x09,0x89,0x00,0xd8,0x1c,0x24,0xdf,0xe0,0xf6,0xc4,0x05,0x7a,0x08,0xdd,0xd8,0xd9,0x05,0x6c,0x09,0x89,0x00,0x59,0xc3,0xd9,0x05,0x68,0x09,0x89,0x00,0x59,0xc3};
 std::array<unsigned char,66> actual{};uint32_t current=0;
 if(!rd(fn,actual)||actual!=expected||!rd(address,current)||current!=fn)return false;
 DWORD old=0,ignored=0;if(!VirtualProtect(reinterpret_cast<void*>(address),4,PAGE_READWRITE,&old))return false;
 LONG replacement=static_cast<LONG>(hookAddress);
 LONG before=InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(address),replacement,static_cast<LONG>(fn));
 bool restored=VirtualProtect(reinterpret_cast<void*>(address),4,old,&ignored)!=0;
 if(!restored&&static_cast<uint32_t>(before)==fn){InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(address),static_cast<LONG>(fn),replacement);VirtualProtect(reinterpret_cast<void*>(address),4,old,&ignored);}
 return restored&&static_cast<uint32_t>(before)==fn;
}
// Install only this verified slot; leave acceleration functional if speed is unavailable.
bool installSpeed(){
 std::array<unsigned char,7> actual{};
 const std::array<unsigned char,7> expected{0xd9,0x81,0xec,0x06,0x00,0x00,0xc3};
 uint32_t current=0;
 if(!rd(speedFn,actual)||actual!=expected||!rd(speedSlot,current)||current!=speedFn)return false;
 DWORD old=0,ignored=0;
 if(!VirtualProtect(reinterpret_cast<void*>(speedSlot),4,PAGE_READWRITE,&old))return false;
 LONG replacement=static_cast<LONG>(reinterpret_cast<uintptr_t>(&speedHook));
 LONG before=InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(speedSlot),replacement,static_cast<LONG>(speedFn));
 bool restored=VirtualProtect(reinterpret_cast<void*>(speedSlot),4,old,&ignored)!=0;
 if(!restored&&static_cast<uint32_t>(before)==speedFn){InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(speedSlot),static_cast<LONG>(speedFn),replacement);VirtualProtect(reinterpret_cast<void*>(speedSlot),4,old,&ignored);}
 return restored&&static_cast<uint32_t>(before)==speedFn;
}
int init(const std::string& path,const rdd::Settings& config,std::ostream& log){
 if(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))!=0x400000)return 4;
 settings=config;
 cachedPlans.reset(settings);

 const auto itaIni=path+"RDD_Performance_v09.ini";

 itaConfig.enabled=GetPrivateProfileIntA(
     "TrafficAvoidance","Enabled",0,
     itaIni.c_str())==1;

 itaConfig.observerOnly=GetPrivateProfileIntA(
     "TrafficAvoidance","ObserverOnly",1,
     itaIni.c_str())!=0;

 itaConfig.enableRadius=GetPrivateProfileIntA(
     "TrafficAvoidance","EnableRadius",0,
     itaIni.c_str())==1;

 log<<"ITA CONFIG enabled="<<itaConfig.enabled
    <<" observerOnly="<<itaConfig.observerOnly
    <<" radiusEnabled="<<itaConfig.enableRadius
    <<std::endl;

 autoCareer=GetPrivateProfileIntA("Career","EnableAutomatic",0,(path+"RDD_Performance_v09.ini").c_str())==1;
 autoSpeed=GetPrivateProfileIntA("Speed","EnableAutomatic",0,(path+"RDD_Performance_v09.ini").c_str())==1;
 const std::array<unsigned char,30> careerSig{0xa1,0x00,0xe0,0x91,0x00,0x85,0xc0,0x74,0x11,0x8b,0x90,0x64,0x19,0x00,0x00,0x33,0xc9,0x83,0xfa,0x02,0x0f,0x94,0xc1,0x8a,0xc1,0xc3,0x32,0xc0,0xc3,0xcc};
 std::array<unsigned char,30> actualCareer{};
 if(!rd(0x605610,actualCareer)||actualCareer!=careerSig){log<<"REFUSED: career signature mismatch\n";return 11;}
 if(!settings.enabled){log<<"DISABLED\n";return 0;}
 uint32_t max=0,acc=0;std::array<unsigned char,6> signature{};
 const std::array<unsigned char,6> expected{0xd9,0x81,0xec,0x06,0x00,0x00};
 if(!rd(slot-4,max)||max!=0x431D60||!rd(slot,acc)||acc!=originalFn||!rd(originalFn,signature)||signature!=expected){log<<"REFUSED: reference mismatch\n";return 6;}
 HMODULE pin=nullptr;if(!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,reinterpret_cast<LPCSTR>(&hook),&pin)){log<<"REFUSED: pin failed\n";return 7;}
 DWORD old=0,ignored=0;if(!VirtualProtect(reinterpret_cast<void*>(slot),4,PAGE_READWRITE,&old)){log<<"REFUSED: protect failed\n";return 8;}
 auto before=InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(slot),static_cast<LONG>(reinterpret_cast<uintptr_t>(&hook)),static_cast<LONG>(originalFn));
 bool restored=VirtualProtect(reinterpret_cast<void*>(slot),4,old,&ignored)!=0;
 if(static_cast<uint32_t>(before)!=originalFn){log<<"REFUSED: slot changed\n";return 9;}
 if(!restored){InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(slot),static_cast<LONG>(originalFn),static_cast<LONG>(reinterpret_cast<uintptr_t>(&hook)));log<<"REFUSED: protection restore failed\n";return 10;}
 bool speedInstalled=installSpeed();
 driveEnabled=GetPrivateProfileIntA("DriveSpeed","EnableAutomatic",1,(path+"RDD_Performance_v09.ini").c_str())==1;
 driveInstalled=installDrive();
 skillEnabled=GetPrivateProfileIntA("Skill","EnableAutomatic",1,(path+"RDD_Performance_v09.ini").c_str())==1;
 bool bounds=rd(0x890968,skillLo)&&rd(0x89096C,skillHi)&&skillLo==0.f&&skillHi==1.f;
 if(bounds){skillInstalled=installSkillSlot(skillSlot,skillFn,0x60,reinterpret_cast<uintptr_t>(&skillHook));shortcutInstalled=installSkillSlot(shortcutSlot,shortcutFn,0x6c,reinterpret_cast<uintptr_t>(&shortcutHook));}
 chanceEnabled=GetPrivateProfileIntA("ShortcutChance","EnableAutomatic",1,(path+"RDD_Performance_v09.ini").c_str())==1;
 chanceInstalled=installChance();
 pidEnabled=GetPrivateProfileIntA("DrivingAnalytics","Enabled",1,(path+"RDD_Performance_v09.ini").c_str())==1;
 pidInstalled=pidEnabled&&installPid();
 nosEnabled=GetPrivateProfileIntA("NitrousAnalytics","Enabled",1,(path+"RDD_Performance_v09.ini").c_str())==1;
 nosDirectEnabled=nosEnabled&&GetPrivateProfileIntA("NitrousAnalytics","DirectHook",0,(path+"RDD_Performance_v09.ini").c_str())==1;
 nosPidEnabled=nosEnabled&&pidInstalled&&GetPrivateProfileIntA("NitrousAnalytics","PidSampling",0,(path+"RDD_Performance_v09.ini").c_str())==1;
 nosInstalled=nosDirectEnabled&&installNos();
 log<<"NOS SLOT installed="<<nosInstalled<<" enabled="<<nosEnabled<<" directEnabled="<<nosDirectEnabled<<" pidSampling="<<nosPidEnabled<<std::endl;
 assistEnabled=GetPrivateProfileIntA("AdaptiveDriving","Enabled",0,(path+"RDD_Performance_v09.ini").c_str())==1;
 stabilityEnabled=GetPrivateProfileIntA("AdaptiveDriving","Stability",0,(path+"RDD_Performance_v09.ini").c_str())==1;
 velocityBalanceEnabled=GetPrivateProfileIntA(
        "AdaptiveDriving","VelocityBalance",1,
        (path+"RDD_Performance_v09.ini").c_str())==1;

  log<<"VELOCITY BALANCE enabled="
     <<velocityBalanceEnabled<<std::endl;

  recoveryAnalytics=GetPrivateProfileIntA(
        "RecoveryAnalytics","Enabled",1,
        (path+"RDD_Performance_v09.ini").c_str()
    )==1;

  temporalRecoveryEnabled=GetPrivateProfileIntA(
        "RecoveryAnalytics","TemporalDetection",1,
        (path+"RDD_Performance_v09.ini").c_str()
    )==1;

  recoveryAssistanceEnabled=GetPrivateProfileIntA(
        "RecoveryAnalytics","Assistance",0,
        (path+"RDD_Performance_v09.ini").c_str()
    )==1;

  log<<"RECOVERY ASSISTANCE enabled="
     <<recoveryAssistanceEnabled<<std::endl;

  log<<"TEMPORAL RECOVERY enabled="
     <<temporalRecoveryEnabled<<std::endl;

  log<<"RECOVERY ANALYTICS enabled="
     <<recoveryAnalytics<<std::endl;

  log<<"ADAPTIVE STABILITY enabled="<<stabilityEnabled<<std::endl;
 log<<"ADAPTIVE DRIVING enabled="<<assistEnabled<<" available="<<(pidInstalled&&driveInstalled&&driveEnabled)<<std::endl;
 log<<"PID SLOT installed="<<pidInstalled<<" enabled="<<pidEnabled<<std::endl;
 log<<"CHANCE SLOT installed="<<chanceInstalled<<" enabled="<<chanceEnabled<<std::endl;
 log<<"SKILL SLOT installed="<<skillInstalled<<" shortcutInstalled="<<shortcutInstalled<<" enabled="<<skillEnabled<<" boundsVerified="<<bounds<<" min="<<skillLo<<" max="<<skillHi<<std::endl;
 log<<"DRIVE SLOT installed="<<driveInstalled<<" enabled="<<driveEnabled<<std::endl;
 log<<"SPEED SLOT installed="<<speedInstalled<<" autoSpeed="<<autoSpeed<<std::endl;
 itaInstalled.store(false);
 itaAttempted.store(false);

 // V216: do not install ITA during startup.

 log<<"ITA SLOT installed="<<itaInstalled.load()
    <<" enabled="<<itaConfig.enabled
    <<" observerOnly="<<itaConfig.observerOnly
    <<std::endl;

 ready.store(true,std::memory_order_release);log<<"PERFORMANCE v0.13 HOOK INSTALLED autoCareer="<<autoCareer<<" preview="<<settings.preview<<std::endl;
 return speedInstalled?0:12;
}
void tick(std::ostream& log){Context c{};bool ok=career(c);uint8_t rank=0;std::string name;bool loaded=profile(rank,name);auto p=cachedPlans.get(rank,name,ok);log<<"rank="<<unsigned(rank)<<" profileLoaded="<<loaded<<" profileAuthorized="<<(loaded&&name==settings.profile&&!name.empty())<<" plannedAccel="<<p.acceleration<<" plannedSpeed="<<p.topSpeed<<" preview="<<settings.preview<<" autoCareer="<<autoCareer<<" autoSpeed="<<autoSpeed<<" accelOriginal="<<accelOriginal.load()<<" accelApplied="<<accelApplied.load()<<" ";log<<"flow="<<c.flow<<" status=0x"<<std::hex<<c.status<<" params=0x"<<c.params<<std::dec<<" mode="<<c.mode<<" context="<<c.kind<<" eventCandidate="<<ok<<" calls="<<calls.load()<<" careerCalls="<<careerCalls.load()<<" contextRejected="<<contextRejected.load()<<" checked="<<checked.load()<<" owned="<<owned.load()<<" denied="<<denied.load()<<" scaled="<<scaled.load()<<" speedCalls="<<speedCalls.load()<<" speedOwned="<<speedOwned.load()<<" speedEligible="<<speedEligible.load()<<" speedRejected="<<speedRejected.load()<<" speedScaled="<<speedScaled.load()<<" speedOriginal="<<speedOriginal.load()<<" speedProposed="<<speedProposed.load()<<" aiSamples="<<aiSamples.load()<<" aiReadRejected="<<aiReadRejected.load()<<" driveCandidate="<<driveCandidate.load()<<" rawLimit="<<rawLimit.load()<<" accelArgument="<<accelArgument.load()<<" accelCaller=0x"<<std::hex<<accelCaller.load()<<" speedCaller=0x"<<speedCaller.load()<<std::dec<<" driveInstalled="<<driveInstalled<<" driveEnabled="<<driveEnabled<<" driveCalls="<<driveCalls.load()<<" driveEligible="<<driveEligible.load()<<" driveRejected="<<driveRejected.load()<<" driveScaled="<<driveScaled.load()<<" driveOriginal="<<driveOriginal.load()<<" driveProposed="<<driveProposed.load()<<" driveLastAppliedInput="<<driveLastAppliedInput.load()<<" driveLastAppliedOutput="<<driveLastAppliedOutput.load()<<" driveUnchanged="<<driveUnchanged.load()<<" driveFactor="<<(loaded?rdd153::factor(settings.races,rank):1.0)<<" skillInstalled="<<skillInstalled<<" shortcutInstalled="<<shortcutInstalled<<" skillEnabled="<<skillEnabled<<" skillCalls="<<skillStats.calls.load()<<" skillEligible="<<skillStats.eligible.load()<<" skillScaled="<<skillStats.scaled.load()<<" skillRejected="<<skillStats.rejected.load()<<" skillLastInput="<<skillStats.input.load()<<" skillLastOutput="<<skillStats.output.load()<<" shortcutCalls="<<shortcutStats.calls.load()<<" shortcutEligible="<<shortcutStats.eligible.load()<<" shortcutScaled="<<shortcutStats.scaled.load()<<" shortcutRejected="<<shortcutStats.rejected.load()<<" shortcutLastInput="<<shortcutStats.input.load()<<" shortcutLastOutput="<<shortcutStats.output.load()<<" skillObserved="<<skillStats.observed.load()<<" skillReturned="<<skillStats.returned.load()<<" skillUnchanged="<<skillStats.unchanged.load()<<" skillBypassed="<<skillStats.bypassed.load()<<" shortcutObserved="<<shortcutStats.observed.load()<<" shortcutReturned="<<shortcutStats.returned.load()<<" shortcutUnchanged="<<shortcutStats.unchanged.load()<<" shortcutBypassed="<<shortcutStats.bypassed.load()<<" skillCaller=0x"<<std::hex<<skillStats.caller.load()<<std::dec<<" shortcutCaller=0x"<<std::hex<<shortcutStats.caller.load()<<std::dec<<" chanceInstalled="<<chanceInstalled<<" chanceEnabled="<<chanceEnabled<<" chanceCalls="<<chanceCalls.load()<<" chanceEligible="<<chanceEligible.load()<<" chanceScaled="<<chanceScaled.load()<<" chanceDisabled="<<chanceDisabled.load()<<" chanceRejected="<<chanceRejected.load()<<" chanceMin="<<chanceMin.load()<<" chanceMax="<<chanceMax.load()<<" chanceReturned="<<chanceReturned.load();pidTick(log);nosTick(log);log<<std::endl;}
}
namespace unified {
int performanceInit(const std::string& path,const rdd::Settings& config,std::ostream& log){return init(path,config,log);}
void performanceTick(std::ostream& log){tick(log);}
}


namespace unified {

void performanceFastTick() {

    try {

        sampleARS236();

    } catch(...) {

        ++arsSamplerRejected;
    }
}

}
