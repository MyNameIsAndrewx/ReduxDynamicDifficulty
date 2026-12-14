#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "PoliceDrivingStatistics.h"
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
#include "PoliceRules.h"
#include "ProgressivePursuitRules.h"
#include "ProgressivePolicePerformance.h"
#include <atomic>
#include "core/Difficulty.h"
static_assert(sizeof(void*)==4);
namespace {
template<class T> bool rd(uint32_t a,T& v){SIZE_T n=0;return a>=0x10000 && a<=0xFFFFFFFFu-sizeof(T) && ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(a),&v,sizeof v,&n)&&n==sizeof v;}
struct Header{uint32_t data,cap,count;bool operator==(const Header&)const=default;};
struct Vehicle{uint32_t iv,kind;bool operator==(const Vehicle&)const=default;};
bool profile(uint8_t& rank,std::string& name){uint32_t db=0,p=0,q=0;uint8_t loaded=0;std::array<char,33> buf{};std::array<char,32> raw{};if(!rd(0x91CF90,db)||!rd(db+3,loaded)||loaded!=1||!rd(db+16,p)||!rd(p+176,rank)||rank<1||rank>15||!rd(p,raw)||!rd(db+16,q)||p!=q)return false;std::memcpy(buf.data(),raw.data(),32);name=buf.data();return true;}

bool owner(uint32_t self) noexcept {
 if(self<0x1004c||self>0xfffff800u)return false;
 uint32_t vt=0,flow=0;
 if(!rd(0x925E90,flow)||flow!=6||!rd(self,vt)||vt!=0x892480)return false;
 Header a{},b{};if(!rd(0x92CD1C,a)||a.cap>65536||a.count>a.cap||a.count>512||a.data<0x10000||a.data%4||a.data>0xffffffffu-a.count*4)return false;
 unsigned matches=0;uint32_t matchIndex=0,matchIv=0;
 for(uint32_t i=0;i<a.count;++i){uint32_t iv=0,ivvt=0,k=0,member=0;
 if(!rd(a.data+i*4,iv)||iv<0x100acu||iv>0xfffffe00u||!rd(iv,ivvt)||ivvt!=0x8AA828||!rd(iv+0x94,k)||k>6||!rd(iv-0xAC+0x100,member))return false;
 if(member==self){if(k!=2)return false;++matches;matchIndex=i;matchIv=iv;}}
 uint32_t iv=0,k=0,member=0;
 return matches==1&&rd(0x92CD1C,b)&&a==b&&rd(a.data+matchIndex*4,iv)&&iv==matchIv&&rd(iv+0x94,k)&&k==2&&rd(iv-0xAC+0x100,member)&&member==self&&rd(0x925E90,flow)&&flow==6;
}
constexpr uint32_t accelSlot=0x8924F8, speedSlot=0x8924F4;
constexpr uint32_t accelFn=0x4223E0, speedFn=0x431D60;
using Accel=float(__thiscall*)(void*,float);
using Speed=float(__thiscall*)(void*);
rdd::Settings settings;
rdd::PlanCache cachedPlans;
std::atomic<bool> ready{false}; bool automatic=false; bool fleetAutomatic=false;
std::atomic<unsigned> accelCalls{0}, speedCalls{0}, eligible{0}, rejected{0}, accelScaled{0}, speedScaled{0};
std::atomic<float> lastOriginal{0},lastProposed{0};
bool context(uint32_t& status,uint32_t& mode,uint32_t& kind){
 uint32_t flow=0, again=0;
 return rd(0x925E90,flow)&&flow==6&&rd(0x91E000,status)&&status>=0x10000&&status<=0xffffd000u&&rd(status+0x1960,mode)&&rd(status+0x1964,kind)&&rd(0x91E000,again)&&again==status&&kind==2;
}
float adjust(void* self,float v,bool speed){
 if(!ready.load(std::memory_order_acquire))return v;
 if(speed)++speedCalls;else ++accelCalls;
 try{
 uint32_t status=0,mode=0,kind=0;uint8_t rank=0;std::string name;
 if(!owner(reinterpret_cast<uint32_t>(self))||!profile(rank,name)||name!=settings.profile||!settings.enabled){++rejected;return v;}
 auto p=cachedPlans.get(rank,name,true);
 if(!p.active||settings.police==rdd::Mode::Original)return v;
 double f=rdd242::performance(settings.police,rank,speed);
 if(!rdd10::valid(v,f,speed)){++rejected;return v;}
 float proposed=rdd10::scale(v,f,speed,true);++eligible;
 lastOriginal.store(v);lastProposed.store(proposed);
 if(!automatic||settings.preview||!context(status,mode,kind))return v;
 uint32_t end=0,m=0,k=0;uint8_t rank2=0;std::string name2;
 if(!profile(rank2,name2)||rank2!=rank||name2!=name||!context(end,m,k)||end!=status||m!=mode||!owner(reinterpret_cast<uint32_t>(self)))return v;
 if(proposed!=v){if(speed)++speedScaled;else ++accelScaled;}
 return proposed;
 }catch(...){return v;}
}
float __fastcall accelHook(void* self,void*,float at){return adjust(self,reinterpret_cast<Accel>(accelFn)(self,at),false);}
float __fastcall speedHook(void* self,void*){return adjust(self,reinterpret_cast<Speed>(speedFn)(self),true);}
bool install(uint32_t slot,uint32_t original,uintptr_t replacement){
 uint32_t current=0;if(!rd(slot,current)||current!=original)return false;
 DWORD old=0,ignored=0;if(!VirtualProtect(reinterpret_cast<void*>(slot),4,PAGE_READWRITE,&old))return false;
 auto before=InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(slot),static_cast<LONG>(replacement),static_cast<LONG>(original));
 bool restored=VirtualProtect(reinterpret_cast<void*>(slot),4,old,&ignored)!=0;
 if(!restored&&static_cast<uint32_t>(before)==original){InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(slot),static_cast<LONG>(original),static_cast<LONG>(replacement));VirtualProtect(reinterpret_cast<void*>(slot),4,old,&ignored);}
 return restored&&static_cast<uint32_t>(before)==original;
}
// The constructor stores base+0x54 in 0x92C67C, and the task
// interface is base+8. Validate both interfaces, not base+0xc4.
using Task=bool(__thiscall*)(void*,void*,float);
constexpr uint32_t taskSlot=0x891974,taskFn=0x43EF00;
std::atomic<unsigned> taskCalls{0}, taskValid{0}, fleetWrites{0}, fleetRestores{0}, fleetConflicts{0};
std::atomic<uint32_t> fleetOriginal{0}, fleetApplied{0};
std::atomic<bool> fleetFault{false};
thread_local bool inTask=false;

// v0.17.2: fleet diagnostic consistency.
std::atomic<uint32_t> fleetSequence{0};
std::atomic<unsigned> fleetDiagnosticBusy{0};
std::atomic<unsigned> fleetDiagnosticChanged{0};

struct FleetSequenceScope {
    FleetSequenceScope() noexcept {
        fleetSequence.fetch_add(1);
    }

    ~FleetSequenceScope() noexcept {
        fleetSequence.fetch_add(1);
    }

    FleetSequenceScope(
        const FleetSequenceScope&
    ) = delete;

    FleetSequenceScope& operator=(
        const FleetSequenceScope&
    ) = delete;
};

std::atomic<uint32_t> observedBase{0}, observedTick{0};
std::atomic<uint32_t> diagPtr{0},diagVT{0},diagSub{0},diagActive{0},diagCap{0},diagMask{0},diagGlobal{0};
bool inspect(uint32_t base,uint32_t& active,uint32_t& cap,bool diagnostic){
 if(base<0x10000||base>0xfffffe00u)return false;
 uint32_t flow=0,g=0,vt=0,sub=0,primary=0,g2=0,flow2=0,mask=0;
 if(!rd(0x925E90,flow)||flow!=6)return false;
 if(rd(base+8,vt))mask|=1;
 if(rd(base+0x54,sub))mask|=2;
 if(rd(base+0x94,active))mask|=4;
 if(rd(base+0x98,cap))mask|=8;
 if(rd(0x92C67C,g))mask|=16;
 if(rd(base,primary))mask|=32;
 if(diagnostic){diagPtr.store(base+8);diagVT.store(vt);diagSub.store(sub);diagActive.store(active);diagCap.store(cap);diagGlobal.store(g);diagMask.store(mask);}
 return mask==63&&primary==0x891978&&vt==0x891970&&sub==0x891900&&g==base+0x54&&active<=256&&cap>0&&cap<=256&&rd(0x92C67C,g2)&&g2==g&&rd(0x925E90,flow2)&&flow2==6;
}
// Scope the change to the game-thread task; never scale a previously scaled cap.
bool __fastcall taskHook(void* self,void*,void* task,float dt){
 ++taskCalls;
 auto original=reinterpret_cast<Task>(taskFn);
 if(inTask)return original(self,task,dt);
 uint32_t ptr=reinterpret_cast<uint32_t>(self),active=0,cap=0;
 if(ptr<0x10008||!inspect(ptr-8,active,cap,true)){observedBase.store(0);return original(self,task,dt);}
 uint32_t base=ptr-8;
 observedBase.store(base);observedTick.store(GetTickCount());++taskValid;
 if(!ready.load(std::memory_order_acquire)||!fleetAutomatic||fleetFault.load()||settings.preview||!settings.enabled||settings.police==rdd::Mode::Original)return original(self,task,dt);
 unsigned target=cap;
 try{
 uint32_t status=0,mode=0,kind=0,end=0,m=0,k=0,a2=0,c2=0;uint8_t rank=0,rank2=0;std::string name,name2;
 if(!context(status,mode,kind)||!profile(rank,name)||name!=settings.profile)return original(self,task,dt);
 auto p=cachedPlans.get(rank,name,true);
 if(!p.active||p.preview)return original(self,task,dt);
 target=rdd10::boundedPopulation(cap,p.policeIndex);
 if(target>=cap||!profile(rank2,name2)||rank2!=rank||name2!=name||!context(end,m,k)||end!=status||m!=mode||!inspect(base,a2,c2,false)||c2!=cap)return original(self,task,dt);
 }catch(...){return original(self,task,dt);}
 auto field=reinterpret_cast<volatile LONG*>(base+0x98);
 MEMORY_BASIC_INFORMATION mem{};
 if(!VirtualQuery(reinterpret_cast<void*>(base+0x98),&mem,sizeof mem)||mem.State!=MEM_COMMIT||(mem.Protect!=PAGE_READWRITE&&mem.Protect!=PAGE_WRITECOPY))return original(self,task,dt);
 FleetSequenceScope sequenceScope;
 inTask=true;
 if(static_cast<uint32_t>(InterlockedCompareExchange(field,static_cast<LONG>(target),static_cast<LONG>(cap)))!=cap){inTask=false;++fleetConflicts;return original(self,task,dt);}
 fleetOriginal.store(cap);fleetApplied.store(target);++fleetWrites;
 bool result=original(self,task,dt);
 // Do not overwrite a different value produced by the engine itself.
 uint32_t g=0,vt=0;
 if(rd(0x92C67C,g)&&g==base+0x54&&rd(base+8,vt)&&vt==0x891970&&static_cast<uint32_t>(InterlockedCompareExchange(field,static_cast<LONG>(cap),static_cast<LONG>(target)))==target)++fleetRestores;
 else{++fleetConflicts;fleetFault.store(true);}
 inTask=false;return result;
}
// Read-only observation: the constructor's global interface is authoritative.
// A paused simulation may not call OnTask for several seconds.
bool fleet(uint32_t& base,uint32_t& active,uint32_t& cap){

 const uint32_t startSequence=
     fleetSequence.load();

 if(startSequence & 1u){
     ++fleetDiagnosticBusy;
     return false;
 }

 uint32_t g=0,g2=0,a=0,c=0,a2=0,c2=0;
 if(!rd(0x92C67C,g)||g<0x10054||g>0xfffffe00u)return false;
 uint32_t ptr=g-0x54;
 if(!inspect(ptr,a,c,false)||!inspect(ptr,a2,c2,false)||a!=a2||c!=c2||!rd(0x92C67C,g2)||g2!=g)return false;
 const uint32_t endSequence=
     fleetSequence.load();

 if(startSequence!=endSequence ||
    (endSequence & 1u)){
     ++fleetDiagnosticChanged;
     return false;
 }

 base=ptr;
 active=a;
 cap=c;

 return true;
}

// PPS v237: independent read-only population observer.

struct PPSPopulation {

    unsigned cops=0;
    unsigned vehicles=0;
    unsigned unknown=0;
    bool valid=false;
};

PPSPopulation observePopulation237() noexcept {

    PPSPopulation result{};

    uint32_t flow=0;
    Header first{},last{};

    if(!rd(0x925E90,flow) ||
       flow!=6 ||
       !rd(0x92CD1C,first) ||
       first.cap>65536 ||
       first.count>first.cap ||
       first.count>512 ||
       first.data<0x10000 ||
       first.data%4 ||
       first.data>0xffffffffu-first.count*4)
        return result;

    std::array<uint32_t,512> seen{};
    unsigned seenCount=0;

    for(uint32_t i=0;i<first.count;++i) {

        uint32_t iv=0,vt=0,kind=0;

        if(!rd(first.data+i*4,iv) ||
           iv<0x100acu ||
           iv>0xfffffe00u ||
           !rd(iv,vt) ||
           vt!=0x8AA828 ||
           !rd(iv+0x94,kind) ||
           kind>6) {

            ++result.unknown;
            continue;
        }

        bool duplicate=false;

        for(unsigned j=0;j<seenCount;++j) {

            if(seen[j]==iv) {

                duplicate=true;
                break;
            }
        }

        if(duplicate)
            continue;

        seen[seenCount++]=iv;

        ++result.vehicles;

        if(kind==2)
            ++result.cops;
    }

    if(!rd(0x92CD1C,last) ||
       first!=last ||
       !rd(0x925E90,flow) ||
       flow!=6)
        return PPSPopulation{};

    result.valid=true;

    return result;
}

// V245: diagnostic-thread-only sampling; no new hooks or game writes.
rdd245::DrivingStatistics drivingStats{};
unsigned drivingTicks=0;
float drivingLastRequested=0.f, drivingLastLimit=0.f;

void observeDriving245(std::ostream& log, bool authorized) {
    unsigned accepted=0;
    if(authorized && ready.load(std::memory_order_acquire)) {
        Header h{}, end{};
        uint32_t status=0, mode=0, kind=0;
        if(context(status,mode,kind) && rd(0x92CD1C,h) &&
           h.cap<=65536 && h.count<=h.cap && h.count<=512 &&
           h.data>=0x10000 && h.data%4==0 &&
           h.data<=0xffffffffu-h.count*4) {
            std::array<uint32_t,512> seen{};
            unsigned count=0;
            std::array<rdd245::DrivingSample,512> samples{};
            unsigned n=0;
            for(uint32_t i=0;i<h.count;++i) {
                uint32_t iv=0,vt=0,k=0,self=0;
                if(!rd(h.data+i*4,iv)||iv<0x100ac||iv>0xfffffe00u||
                   !rd(iv,vt)||vt!=0x8AA828||!rd(iv+0x94,k)||k!=2)
                    continue;
                if(!rd(iv-0xAC+0x100,self)||!owner(self)) {
                    samples[n++]={}; continue;
                }
                bool duplicate=false;
                for(unsigned j=0;j<count;++j) if(seen[j]==self) duplicate=true;
                if(duplicate) continue;
                seen[count++]=self;
                float requested=0.f,limit=0.f;
                if(!rd(self+0x38,requested)||!rd(self+0x6ec,limit)||
                   requested>250.f||limit>250.f||!owner(self)) {
                    samples[n++]={}; continue;
                }
                samples[n++]=rdd245::observe(requested,limit);
            }
            uint32_t st2=0,m2=0,k2=0;
            if(rd(0x92CD1C,end)&&end==h&&context(st2,m2,k2)&&
               st2==status&&m2==mode&&k2==kind) {
                ++drivingTicks;
                for(unsigned i=0;i<n;++i) {
                    drivingStats.add(samples[i]);
                    if(samples[i].valid) {
                        ++accepted;
                        drivingLastRequested=samples[i].requested;
                        drivingLastLimit=samples[i].nominalLimit;
                    }
                }
            }
        }
    }
    log<<" driveObserverOnly=1"
       <<" driveTicks="<<drivingTicks
       <<" driveTickSamples="<<accepted
       <<" driveSamples="<<drivingStats.samples
       <<" driveRejected="<<drivingStats.rejected
       <<" driveRequested="<<drivingLastRequested
       <<" driveNominalLimit="<<drivingLastLimit
       <<" driveMeanRatio="<<drivingStats.meanRatio()
       <<" driveMinRatio="<<drivingStats.minRatio
       <<" driveMaxRatio="<<drivingStats.maxRatio
       <<" driveZeroSamples="<<drivingStats.zeroSamples
       <<" drivePositiveSamples="<<drivingStats.positiveSamples
       <<" drivePositiveMeanRatio="<<drivingStats.positiveMeanRatio()
       <<" driveBucket0="<<drivingStats.distribution[0]
       <<" driveBucket1="<<drivingStats.distribution[1]
       <<" driveBucket2="<<drivingStats.distribution[2]
       <<" driveBucket3="<<drivingStats.distribution[3]
       <<" driveBucket4="<<drivingStats.distribution[4];
}

int init(const std::string& path,const rdd::Settings& config,std::ostream& log){
 if(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))!=0x400000)return 4;
 settings=config;
 cachedPlans.reset(settings);
 automatic=GetPrivateProfileIntA("Police","EnablePerformance",0,(path+"RDD_Police_v10.ini").c_str())==1;
 fleetAutomatic=GetPrivateProfileIntA("Police","EnableFleet",0,(path+"RDD_Police_v10.ini").c_str())==1;
 std::array<unsigned char,6> a{};std::array<unsigned char,7> b{};
 if(!rd(accelFn,a)||a!=std::array<unsigned char,6>{0xd9,0x81,0xec,0x06,0,0}||!rd(speedFn,b)||b!=std::array<unsigned char,7>{0xd9,0x81,0xec,0x06,0,0,0xc3})return 6;
 HMODULE pin=nullptr;if(!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,reinterpret_cast<LPCSTR>(&accelHook),&pin))return 7;
 bool ai=install(accelSlot,accelFn,reinterpret_cast<uintptr_t>(&accelHook));bool si=install(speedSlot,speedFn,reinterpret_cast<uintptr_t>(&speedHook));
 std::array<unsigned char,8> taskBytes{};bool ti=rd(taskFn,taskBytes)&&taskBytes==std::array<unsigned char,8>{0x8b,0x44,0x24,0x04,0x57,0x8b,0xf9,0xd9}&&install(taskSlot,taskFn,reinterpret_cast<uintptr_t>(&taskHook));
 log<<"POLICE V246 Driving Analytics Refinement taskInstalled="<<ti<<" accelInstalled="<<ai<<" speedInstalled="<<si<<" automatic="<<automatic<<" preview="<<settings.preview<<" fleetAutomatic="<<fleetAutomatic<<" fleetWrites=0"<<std::endl;
 ready.store(ai&&si,std::memory_order_release);
 return ai&&si&&ti?0:12;
}
void tick(std::ostream& log){uint32_t base=0,active=0,cap=0,status=0,mode=0,kind=0,flow=0;bool cv=context(status,mode,kind);rd(0x925E90,flow);bool fv=fleet(base,active,cap);uint8_t rank=0;std::string name;bool pv=profile(rank,name)&&name==settings.profile;unsigned proposed=cap;try{if(fv&&pv&&settings.enabled)proposed=rdd10::boundedPopulation(cap,cachedPlans.get(rank,name,true).policeIndex);}catch(...){};
 double plannedPoliceIndex=1.0;
 double plannedPoliceAccel=1.0;
 double plannedPoliceSpeed=1.0;
 bool policePlanValid=false;

 try{
     if(pv && settings.enabled){
         auto plan=cachedPlans.get(rank,name,true
         );

         if(plan.active){
             plannedPoliceIndex=
                 plan.policeIndex;

             plannedPoliceAccel=
                 rdd242::performance(settings.police,rank,false);

             plannedPoliceSpeed=
                 rdd242::performance(settings.police,rank,true);

             policePlanValid=true;
         }
     }
 }catch(...){}


  const auto population=observePopulation237();

  log<<"ppsObserverOnly=1"
     <<" ppsRegistryValid="<<population.valid
     <<" ppsRegistryVehicles="<<population.vehicles
     <<" ppsRegistryCops="<<population.cops
     <<" ppsRegistryUnknown="<<population.unknown
     <<" ppsHeatKnown=0";

  for(unsigned heat=1;heat<=10;++heat) {

      unsigned target=0;

      if(fv && pv && settings.enabled)
          target=rdd237::targetPopulation(
              settings.police,
              rank,
              heat,
              cap
          );

      log<<" ppsTargetH"<<heat<<"="<<target;
  }

  observeDriving245(log, cv && pv && settings.enabled);

  log<<" policePlanValid="
<<policePlanValid
    <<" plannedPoliceIndex="<<plannedPoliceIndex
    <<" plannedPoliceAccel="<<plannedPoliceAccel
    <<" plannedPoliceSpeed="<<plannedPoliceSpeed
    <<" fleetSequence="<<fleetSequence.load()
    <<" fleetDiagnosticBusy="<<fleetDiagnosticBusy.load()
    <<" fleetDiagnosticChanged="<<fleetDiagnosticChanged.load()
    <<" flow="<<flow<<" mode="<<mode<<" context="<<kind<<" careerConfirmed="<<cv<<" profileAuthorized="<<pv<<" rank="<<unsigned(rank)<<" taskCalls="<<taskCalls.load()<<" diagPtr="<<std::hex<<diagPtr.load()<<" diagVT="<<diagVT.load()<<" diagSub="<<diagSub.load()<<" diagGlobal="<<diagGlobal.load()<<std::dec<<" diagMask="<<diagMask.load()<<" diagActive="<<diagActive.load()<<" diagCap="<<diagCap.load()<<" taskValid="<<taskValid.load()<<" fleetValid="<<fv<<" active="<<active<<" cap="<<cap<<" capProposed="<<proposed<<" fleetWrites="<<fleetWrites.load()<<" fleetRestores="<<fleetRestores.load()<<" fleetConflicts="<<fleetConflicts.load()<<" fleetFault="<<fleetFault.load()<<" fleetOriginal="<<fleetOriginal.load()<<" fleetApplied="<<fleetApplied.load()<<" accelCalls="<<accelCalls.load()<<" speedCalls="<<speedCalls.load()<<" eligible="<<eligible.load()<<" rejected="<<rejected.load()<<" accelScaled="<<accelScaled.load()<<" speedScaled="<<speedScaled.load()<<" original="<<lastOriginal.load()<<" proposed="<<lastProposed.load()<<std::endl;}
}
namespace unified {
int policeInit(const std::string& path,const rdd::Settings& config,std::ostream& log){return init(path,config,log);}
void policeTick(std::ostream& log){tick(log);}
}



