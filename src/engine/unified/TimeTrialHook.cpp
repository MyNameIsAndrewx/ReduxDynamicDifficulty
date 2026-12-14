#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdint>
#include <array>
#include <fstream>
#include <string>
#include <cstring>
#include <mutex>
#include <atomic>
#include "core/Difficulty.h"
#include "TimeTrialRules.h"
#include "TimeTrialProportionalRules.h"
#include <MinHook.h>
static_assert(sizeof(void*)==4);
namespace {
template<class T> bool rd(uint32_t a,T& v){SIZE_T n=0;return a>=0x10000 && a<=0xFFFFFFFFu-sizeof(T) && ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(a),&v,sizeof v,&n)&&n==sizeof v;}
bool profile(uint8_t& rank,std::string& name){uint32_t db=0,p=0,q=0;uint8_t loaded=0;std::array<char,33> buf{};std::array<char,32> raw{};if(!rd(0x91CF90,db)||!rd(db+3,loaded)||loaded!=1||!rd(db+16,p)||!rd(p+176,rank)||rank<1||rank>15||!rd(p,raw)||!rd(db+16,q)||p!=q)return false;std::memcpy(buf.data(),raw.data(),32);name=buf.data();return true;}

constexpr uint32_t site=0x5FE09E, original=0x5FC260;
using Getter=float(__thiscall*)(void*);
rdd::Settings settings;
rdd::PlanCache cachedPlans;
std::atomic<bool> ready{false};
bool automatic=false;
bool proportionalRequested=false;
std::atomic<bool> proportionalActive{false};
std::atomic<unsigned> scaled{0}, typeRejected{0};
std::atomic<unsigned> budgetProtected{0};

std::atomic<unsigned> rejectFlow{0};
std::atomic<unsigned> rejectStatus{0};
std::atomic<unsigned> rejectContext{0};
std::atomic<unsigned> rejectParams{0};
std::atomic<unsigned> rejectProfile{0};
std::atomic<unsigned> rejectTimer{0};
std::atomic<unsigned> rejectPlan{0};
std::atomic<unsigned> rejectLimit{0};
std::atomic<unsigned> rejectBudget{0};
std::atomic<unsigned> rejectLiveType{0};
std::atomic<unsigned> rejectRevalidation{0};
std::atomic<unsigned> calls{0}, accepted{0}, hudCalls{0}, typeCalls{0}, paramTypeCalls{0};
struct Sample {uint32_t status=0,params=0,mode=0,kind=0; unsigned rank=0; float limit=0,bonus=0,start=0,total=0,proposed=0; uint8_t running=0; float budgetOriginal=0,budgetProposed=0,returned=0; uint32_t liveHud=0xffffffffu,liveParam=0xffffffffu;};
std::mutex lock;
Sample last;
struct TypeSample {uint32_t status=0, params=0, value=0xffffffffu;};
TypeSample hudType, paramType;
float hudLimit=0; uint32_t hudParams=0;
using TypeGetter=uint32_t(__thiscall*)(void*);
void captureType(void* self,uint32_t value,bool fromParams) {
 try {uint32_t flow=0,status=0,params=0,mode=0,kind=0;
 if(!rd(0x925E90,flow)||flow!=6||!rd(0x91E000,status)||status<0x10000||status>0xffffd000u||!rd(status+0x1960,mode)||mode!=1||!rd(status+0x1964,kind)||kind!=2||!rd(status+0x1968,params)||!params||reinterpret_cast<uint32_t>(self)!=(fromParams?params:status))return;
 std::lock_guard<std::mutex> g(lock); (fromParams?paramType:hudType)={status,params,value};
 }catch(...){}
}
uint32_t __fastcall observeHudType(void* self,void*) {
 auto v=reinterpret_cast<TypeGetter>(0x404A70)(self);
 if(ready.load(std::memory_order_acquire)){++typeCalls;captureType(self,v,false);}return v;
}
uint32_t __fastcall observeParamType(void* self,void*) {
 auto v=reinterpret_cast<TypeGetter>(0x5FAA20)(self);
 if(ready.load(std::memory_order_acquire)){++paramTypeCalls;captureType(self,v,true);}return v;
}
float __fastcall observeHudLimit(void* self,void*) {
 float v=reinterpret_cast<Getter>(original)(self);
 if(ready.load(std::memory_order_acquire)){++hudCalls;try{std::lock_guard<std::mutex> g(lock);hudParams=reinterpret_cast<uint32_t>(self);hudLimit=v;}catch(...){}}return v;
}

float __fastcall observe(void* self,void*) {
 float value=reinterpret_cast<Getter>(original)(self);
 if(!ready.load(std::memory_order_acquire))return value;
 ++calls;
 try {
 Sample s; uint32_t flow=0,again=0; uint8_t rank=0; std::string name;
 if(!rd(0x925E90,flow)||flow!=6){
     ++rejectFlow;
     return value;
 }

 if(!rd(0x91E000,s.status)||
    s.status<0x10000||
    s.status>0xffffd000u){
     ++rejectStatus;
     return value;
 }

 if(!rd(s.status+0x1960,s.mode)||
    !rd(s.status+0x1964,s.kind)){
     ++rejectContext;
     return value;
 }

 if(!rd(s.status+0x1968,s.params)||
    s.params!=reinterpret_cast<uint32_t>(self)||
    !s.params){
     ++rejectParams;
     return value;
 }

 if(s.mode!=1||s.kind!=2){
     ++rejectContext;
     return value;
 }

 if(!profile(rank,name)||name!=settings.profile){
     ++rejectProfile;
     return value;
 }
 if(!rd(s.status+0x1970,s.start)||
    !rd(s.status+0x1974,s.total)||
    !rd(s.status+0x1978,s.running)||
    !rd(s.status+0x1980,s.bonus)||
    !rd(0x91E000,again)||
    again!=s.status){
     ++rejectTimer;
     return value;
 }
 auto plan=cachedPlans.get(rank,name,true); s.rank=rank;s.limit=value;
 if(!plan.active){
     ++rejectPlan;
     return value;
 }

 if(!rdd11::candidate(value,plan.timeLimit)){
     ++rejectLimit;
     return value;
 }

 if(!rdd11::budgetValid(value,s.bonus,plan.timeLimit))
     ++rejectBudget;
 s.proposed=rdd11::proposed(value,plan.timeLimit); if(rdd11::budgetValid(value,s.bonus,plan.timeLimit)){s.budgetOriginal=value+s.bonus;s.budgetProposed=rdd11::budget(value,s.bonus,plan.timeLimit);}s.returned=value;

 if(proportionalActive.load() &&
    rdd11::budgetValid(value,s.bonus,plan.timeLimit)) {

    // Estimated original budget, assuming all accumulated
    // awards were scaled using the current factor.
    s.budgetOriginal=static_cast<float>(
        double(value)+s.bonus/plan.timeLimit
    );

    s.budgetProposed=
        rdd206::initialTime(value,plan.timeLimit)+s.bonus;
 }
 // Query the original type functions directly, never authorize on cached samples.
 if(automatic&&!plan.preview&&rdd11::budgetValid(value,s.bonus,plan.timeLimit)){
   s.liveHud=reinterpret_cast<TypeGetter>(0x404A70)(reinterpret_cast<void*>(s.status));
   s.liveParam=reinterpret_cast<TypeGetter>(0x5FAA20)(self);
   uint32_t current=0,params=0,mode=0,kind=0,flowNow=0;
   uint8_t rankNow=0; std::string nameNow; float bonusNow=0;
   if(rdd11::authorized(automatic,plan.preview,s.liveHud,s.liveParam)&&rd(0x925E90,flowNow)&&flowNow==6&&rd(0x91E000,current)&&current==s.status&&rd(current+0x1968,params)&&params==s.params&&rd(current+0x1960,mode)&&mode==1&&rd(current+0x1964,kind)&&kind==2&&rd(current+0x1980,bonusNow)&&bonusNow==s.bonus&&profile(rankNow,nameNow)&&rankNow==rank&&nameNow==name){
     s.returned=proportionalActive.load()
        ? rdd206::initialTime(value,plan.timeLimit)
        : rdd11::compensated(
            value,s.bonus,plan.timeLimit
          );

      const double requested=
          (double(value)+s.bonus)*plan.timeLimit-s.bonus;

      if(!proportionalActive.load() &&
          requested<double(value)*.5)
          ++budgetProtected;
   }else {
     ++typeRejected;

     if(s.liveHud!=4||s.liveParam!=4)
         ++rejectLiveType;
     else
         ++rejectRevalidation;
   }
 }
 {std::lock_guard<std::mutex> guard(lock);last=s;++accepted;}
 if(s.returned!=value)++scaled;
 return s.returned;
 }catch(...){} return value;
}
using AwardBonusFn = void(__thiscall*)(void*,float);

AwardBonusFn originalAward = nullptr;

std::atomic<bool> bonusInstalled{false};
std::atomic<unsigned> bonusCalls{0};
std::atomic<unsigned> bonusEligible{0};
std::atomic<unsigned> bonusVerified{0};
std::atomic<unsigned> bonusScaled{0};

std::mutex bonusLock;

struct BonusSample {
    float argument=0;
    float applied=0;
    float before=0;
    float after=0;
    float observedDelta=0;
    unsigned rank=0;
};

BonusSample bonusLast;

void __fastcall observeAwardBonus(
    void* self,
    void*,
    float seconds
) {
    ++bonusCalls;

    bool eligible=false;
    float applied=seconds;
    BonusSample sample;

    try {
        uint32_t flow=0,status=0,params=0;
        uint32_t mode=0,kind=0;
        uint8_t rank=0;
        std::string name;

        if(ready.load(std::memory_order_acquire) &&
           rd(0x925E90,flow) && flow==6 &&
           rd(0x91E000,status) &&
           status>=0x10000 &&
           status<=0xffffd000u &&
           status==reinterpret_cast<uint32_t>(self) &&
           rd(status+0x1960,mode) && mode==1 &&
           rd(status+0x1964,kind) && kind==2 &&
           rd(status+0x1968,params) && params &&
           profile(rank,name) &&
           name==settings.profile &&
           rdd206::validAmount(seconds) &&
           rd(status+0x1980,sample.before)) {

            auto plan=cachedPlans.get(rank,name,true);

            auto a=reinterpret_cast<TypeGetter>(
                0x404A70
            )(self);

            auto b=reinterpret_cast<TypeGetter>(
                0x5FAA20
            )(reinterpret_cast<void*>(params));

            eligible=plan.active &&
                     a==4 && b==4;

            if(eligible) {
                sample.argument=seconds;
                sample.rank=rank;

                uint32_t current=0,paramsNow=0;
                uint32_t modeNow=0,kindNow=0;
                uint32_t flowNow=0;
                uint8_t rankNow=0;
                std::string nameNow;
                float bonusNow=0;

                if(proportionalActive.load() &&
                   rdd11::authorized(
                       automatic,plan.preview,a,b
                   ) &&
                   rd(0x925E90,flowNow) &&
                   flowNow==6 &&
                   rd(0x91E000,current) &&
                   current==status &&
                   rd(status+0x1968,paramsNow) &&
                   paramsNow==params &&
                   rd(status+0x1960,modeNow) &&
                   modeNow==1 &&
                   rd(status+0x1964,kindNow) &&
                   kindNow==2 &&
                   rd(status+0x1980,bonusNow) &&
                   bonusNow==sample.before &&
                   profile(rankNow,nameNow) &&
                   rankNow==rank &&
                   nameNow==name) {

                    const float limit=
                        reinterpret_cast<Getter>(
                            original
                        )(reinterpret_cast<void*>(params));

                    if(rdd11::budgetValid(
                        limit,bonusNow,plan.timeLimit
                    )) {
                        applied=rdd206::checkpointBonus(
                            seconds,plan.timeLimit
                        );
                    }
                }

                sample.applied=applied;
                ++bonusEligible;
            }
        }
    } catch(...) {
        eligible=false;
    }

    // Preserve the original behavior.
    originalAward(self,applied);

    if(applied!=seconds)
        ++bonusScaled;

    if(eligible) {
        try {
            uint32_t status=0;

            if(rd(0x91E000,status) &&
               status==reinterpret_cast<uint32_t>(self) &&
               rd(status+0x1980,sample.after)) {

                sample.observedDelta=
                    sample.after-sample.before;

                if(std::abs(
                    sample.observedDelta-applied
                )<0.01f) {
                    ++bonusVerified;
                }

                std::lock_guard<std::mutex> g(bonusLock);
                bonusLast=sample;
            }
        } catch(...) {}
    }
}

bool installBonusObserver(std::ostream& log) {

    constexpr uint32_t address=0x5FE600;

    const std::array<uint8_t,9> expected{
        0x53,0x8B,0xD9,
        0x8B,0x83,0x58,0x19,0,0
    };

    std::array<uint8_t,9> actual{};
    uint32_t flow=99;

    if(!rd(address,actual) ||
       actual!=expected ||
       !rd(0x925E90,flow) || flow!=0) {
        log<<"BONUS HOOK signatureRejected=1"
           <<std::endl;
        return false;
    }

    MH_STATUS result=MH_Initialize();

    if(result!=MH_OK &&
       result!=MH_ERROR_ALREADY_INITIALIZED) {
        log<<"BONUS HOOK initialize="<<int(result)
           <<std::endl;
        return false;
    }

    auto entry=reinterpret_cast<LPVOID>(address);
    LPVOID trampoline=nullptr;

    result=MH_CreateHook(
        entry,
        reinterpret_cast<LPVOID>(&observeAwardBonus),
        &trampoline
    );

    if(result!=MH_OK || !trampoline) {
        if(result==MH_OK)
            MH_RemoveHook(entry);

        log<<"BONUS HOOK create="<<int(result)
           <<std::endl;
        return false;
    }

    originalAward=
        reinterpret_cast<AwardBonusFn>(trampoline);

    if(!rd(0x925E90,flow) || flow!=0) {
        MH_RemoveHook(entry);
        originalAward=nullptr;
        return false;
    }

    result=MH_EnableHook(entry);

    if(result!=MH_OK) {
        MH_RemoveHook(entry);

        log<<"BONUS HOOK enable="<<int(result)
           <<std::endl;
        return false;
    }

    bonusInstalled.store(true);

    log<<"BONUS HOOK installed=1"
       <<" observerOnly="<<!proportionalRequested
       <<" legacyActive=1"
       <<std::endl;

    return true;
}

void inspectBonusRegistration(std::ostream& log) {

    std::array<uint8_t, 9> entry{};
    std::array<uint8_t, 5> registration{};

    const std::array<uint8_t, 9> expectedEntry{
        0x53, 0x8B, 0xD9,
        0x8B, 0x83, 0x58,
        0x19, 0x00, 0x00
    };

    const std::array<uint8_t, 5> expectedRegistration{
        0xB8, 0x00, 0xE6, 0x5F, 0x00
    };

    const bool entryValid =
        rd(0x5FE600, entry) &&
        entry == expectedEntry;

    const bool registrationValid =
        rd(0x61EE6B, registration) &&
        registration == expectedRegistration;

    uint32_t flow = 99;
    const bool flowValid = rd(0x925E90, flow);

    log << "BONUS RESEARCH"
        << " entryValid=" << entryValid
        << " registrationValid=" << registrationValid
        << " flowValid=" << flowValid
        << " flow=" << flow
        << " proportionalRules=1"
        << " proportionalActive=0"
        << " legacyActive=1"
        << std::endl;
}

int init(const std::string& path,const rdd::Settings& config,std::ostream& log){
 if(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))!=0x400000)return 4;
 settings=config;
 cachedPlans.reset(settings);
 inspectBonusRegistration(log);
 automatic=GetPrivateProfileIntA("TimeTrials","EnableAutomatic",0,(path+"RDD_TimeTrial_v11.ini").c_str())==1;
 std::array<uint8_t,11> sig{};uint32_t flow=99;
 if(!rd(site,sig)||sig!=std::array<uint8_t,11>{0xe8,0xbd,0xe1,0xff,0xff,0xd8,0x86,0x80,0x19,0,0}||!rd(0x925E90,flow)||flow!=0){log<<"NOT INSTALLED: signature or startup flow mismatch"<<std::endl;return 6;}
 struct Patch {uint32_t at; std::array<uint8_t,5> bytes; uint32_t dest;};
 const std::array<Patch,4> patches{{
 {site,{0xe8,0xbd,0xe1,0xff,0xff},reinterpret_cast<uint32_t>(&observe)},
 {0x6F1D67,{0xe8,0x04,0x2d,0xd1,0xff},reinterpret_cast<uint32_t>(&observeHudType)},
 {0x602FD5,{0xe8,0x46,0x7a,0xff,0xff},reinterpret_cast<uint32_t>(&observeParamType)},
 {0x6F1D87,{0xe8,0xd4,0xa4,0xf0,0xff},reinterpret_cast<uint32_t>(&observeHudLimit)}
 }};
 for(const auto& p:patches){std::array<uint8_t,5> actual{};if(!rd(p.at,actual)||actual!=p.bytes){log<<"NOT INSTALLED: call mismatch "<<std::hex<<p.at<<std::endl;return 7;}}
 HMODULE pin=nullptr;if(!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,reinterpret_cast<LPCSTR>(&observe),&pin))return 8;
 unsigned installed=0;
 for(const auto& p:patches){DWORD old=0,tmp=0; if(!rd(0x925E90,flow)||flow!=0||!VirtualProtect(reinterpret_cast<void*>(p.at),5,PAGE_EXECUTE_READWRITE,&old))break;
 uint32_t rel=p.dest-(p.at+5);std::memcpy(reinterpret_cast<void*>(p.at+1),&rel,4);FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void*>(p.at),5);
 if(!VirtualProtect(reinterpret_cast<void*>(p.at),5,old,&tmp))break; ++installed;}
 ready.store(installed==patches.size(),std::memory_order_release);
 log<<"TIME TRIAL v0.18.2 hooks="<<installed<<" automatic="<<automatic<<" preview="<<settings.preview<<" scaled=0"<<std::endl;
 if(!ready.load())return 9;
 proportionalRequested=GetPrivateProfileIntA(
        "TimeTrials",
        "EnableProportional",
        0,
        (path+"RDD_TimeTrial_v11.ini").c_str()
    )==1;

    const bool installedBonus=installBonusObserver(log);

    proportionalActive.store(
        proportionalRequested &&
        installedBonus &&
        automatic &&
        !settings.preview &&
        ready.load()
    );

    log<<"TIME MODE"
       <<" proportionalRequested="<<proportionalRequested
       <<" proportionalActive="<<proportionalActive.load()
       <<" legacyActive="<<!proportionalActive.load()
       <<std::endl;
 return 0;
}
void tick(std::ostream& log){Sample s;TypeSample h,p;float hl=0;uint32_t hp=0;{std::lock_guard<std::mutex> guard(lock);s=last;h=hudType;p=paramType;hl=hudLimit;hp=hudParams;}uint32_t f=0;rd(0x925E90,f);log<<"flow="<<f<<" calls="<<calls.load()<<" eligible="<<accepted.load()<<" sampleMode="<<s.mode<<" sampleContext="<<s.kind<<" rank="<<s.rank<<" params="<<std::hex<<s.params<<std::dec<<" limit="<<s.limit<<" bonusCandidate="<<s.bonus<<" timerStart="<<s.start<<" timerTotal="<<s.total<<" running="<<unsigned(s.running)<<" proposed="<<s.proposed<<" budgetOriginal="<<s.budgetOriginal<<" budgetProposed="<<s.budgetProposed<<" hudTypeCalls="<<typeCalls.load()<<" hudType="<<(s.params&&h.status==s.status&&h.params==s.params?int(h.value):-1)<<" paramTypeCalls="<<paramTypeCalls.load()<<" paramType="<<(s.params&&p.status==s.status&&p.params==s.params?int(p.value):-1)<<" hudLimitCalls="<<hudCalls.load()<<" hudLimit="<<(s.params&&hp==s.params?hl:-1.f)<<" liveHud="<<int(s.liveHud)<<" liveParam="<<int(s.liveParam)<<" effectiveBudget="<<
      (s.budgetOriginal>0?s.returned+s.bonus:0)
    <<" budgetProtected="<<budgetProtected.load()
    <<" rejectFlow="<<rejectFlow.load()
    <<" rejectStatus="<<rejectStatus.load()
    <<" rejectContext="<<rejectContext.load()
    <<" rejectParams="<<rejectParams.load()
    <<" rejectProfile="<<rejectProfile.load()
    <<" rejectTimer="<<rejectTimer.load()
    <<" rejectPlan="<<rejectPlan.load()
    <<" rejectLimit="<<rejectLimit.load()
    <<" rejectBudget="<<rejectBudget.load()
    <<" rejectLiveType="<<rejectLiveType.load()
    <<" rejectRevalidation="<<rejectRevalidation.load()
    <<" bonusHook="<<bonusInstalled.load()
    <<" bonusCalls="<<bonusCalls.load()
    <<" bonusEligible="<<bonusEligible.load()
    <<" bonusVerified="<<bonusVerified.load()
    <<" bonusScaled="<<bonusScaled.load()
    <<" proportionalActive="<<proportionalActive.load()
    <<" returned="<<s.returned<<" typeRejected="<<typeRejected.load()<<" scaled="<<scaled.load()<<std::endl;}
}
namespace unified {
int trialsInit(const std::string& path,const rdd::Settings& config,std::ostream& log){return init(path,config,log);}
void trialsTick(std::ostream& log){
    tick(log);

    if(bonusInstalled.load()) {
        BonusSample s;

        {
            std::lock_guard<std::mutex> g(bonusLock);
            s=bonusLast;
        }

        log<<"BONUS SAMPLE"
           <<" calls="<<bonusCalls.load()
           <<" eligible="<<bonusEligible.load()
           <<" verified="<<bonusVerified.load()
           <<" rank="<<s.rank
           <<" argument="<<s.argument
           <<" applied="<<s.applied
           <<" before="<<s.before
           <<" after="<<s.after
           <<" delta="<<s.observedDelta
           <<std::endl;
    }
}
}
