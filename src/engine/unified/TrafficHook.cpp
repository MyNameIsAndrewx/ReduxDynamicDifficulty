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
#include "TrafficRules.h"
static_assert(sizeof(void*)==4);
namespace {
template<class T> bool rd(uint32_t a,T& v){SIZE_T n=0;return a>=0x10000 && a<=0xFFFFFFFFu-sizeof(T) && ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(a),&v,sizeof v,&n)&&n==sizeof v;}
bool profile(uint8_t& rank,std::string& name){uint32_t db=0,p=0,q=0;uint8_t loaded=0;std::array<char,33> buf{};std::array<char,32> raw{};if(!rd(0x91CF90,db)||!rd(db+3,loaded)||loaded!=1||!rd(db+16,p)||!rd(p+176,rank)||rank<1||rank>15||!rd(p,raw)||!rd(db+16,q)||p!=q)return false;std::memcpy(buf.data(),raw.data(),32);name=buf.data();return true;}

constexpr uint32_t site=0x60DC27, original=0x5FABB0;
using Getter=int(__thiscall*)(void*);
rdd::Settings settings;
rdd::PlanCache cachedPlans;
std::atomic<bool> ready{false};
bool automatic=false;
int configuredDensity=-1;
std::mutex lock;
struct Sample {uint32_t flow=0,status=0,params=0,mode=0,kind=0; unsigned rank=0; int level=-1, proposed=-1, offset=0; bool authorized=false; int returned=-1;};
Sample last; unsigned calls=0,eligible=0,known=0,scaled=0,positive=0;
int __fastcall observe(void* self,void*) {
 int value=reinterpret_cast<Getter>(original)(self);
 if(!ready.load(std::memory_order_acquire))return value;
 try {Sample s; s.level=s.proposed=s.returned=value; uint8_t rank=0; std::string name;
 rd(0x925E90,s.flow);
 if(rd(0x91E000,s.status)&&s.status>=0x10000&&s.status<=0xffffd000u&&rd(s.status+0x1960,s.mode)&&rd(s.status+0x1964,s.kind)&&rd(s.status+0x1968,s.params)&&s.params==reinterpret_cast<uint32_t>(self)&&s.params&&s.kind==2&&s.flow==6&&s.mode==1&&profile(rank,name)&&name==settings.profile){
  auto plan=cachedPlans.get(rank,name,true); s.rank=rank;s.authorized=plan.active;s.offset=0;
  if(s.authorized){s.proposed=rdd12::selectedDensity(value,configuredDensity); uint32_t status2=0,params2=0,mode2=0,kind2=0,flow2=0; if(automatic&&!plan.preview&&rd(0x91E000,status2)&&status2==s.status&&rd(status2+0x1968,params2)&&params2==s.params&&rd(status2+0x1960,mode2)&&mode2==1&&rd(status2+0x1964,kind2)&&kind2==2&&rd(0x925E90,flow2)&&flow2==6)s.returned=s.proposed;}
 }
 std::lock_guard<std::mutex> g(lock);last=s;++calls;if(s.authorized){++eligible;if(rdd12::known(value)){++known;if(value>0)++positive;}}if(s.returned!=value)++scaled;return s.returned;
 }catch(...){} return value;
}
int init(const std::string& path,const rdd::Settings& config,std::ostream& log){
 if(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))!=0x400000)return 4;
 settings=config;
 cachedPlans.reset(settings);
 automatic=GetPrivateProfileIntA("Traffic","EnableAutomatic",0,(path+"RDD_Traffic_v12.ini").c_str())==1;
 configuredDensity=static_cast<int>(
        GetPrivateProfileIntA(
            "Traffic","Density",-1,
            (path+"RDD_Traffic_v12.ini").c_str()
        )
    );

    if(!rdd12::validDensity(configuredDensity))
        configuredDensity=-1;

    std::array<uint8_t,12> sig{};uint32_t flow=99;
 if(!rd(site,sig)||sig!=std::array<uint8_t,12>{0xe8,0x84,0xcf,0xfe,0xff,0x8b,0x7c,0x24,0x24,0x83,0xc7,0x04}||!rd(0x925E90,flow)||flow!=0){log<<"NOT INSTALLED: signature or startup flow mismatch"<<std::endl;return 6;}
 HMODULE pin=nullptr;if(!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,reinterpret_cast<LPCSTR>(&observe),&pin))return 8;
 DWORD old=0,tmp=0;if(!rd(0x925E90,flow)||flow!=0||!VirtualProtect(reinterpret_cast<void*>(site),5,PAGE_EXECUTE_READWRITE,&old))return 9;
 uint32_t rel=reinterpret_cast<uint32_t>(&observe)-(site+5);std::memcpy(reinterpret_cast<void*>(site+1),&rel,4);FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void*>(site),5);
 if(!VirtualProtect(reinterpret_cast<void*>(site),5,old,&tmp)){log<<"NOT READY: protection restore failed"<<std::endl;return 10;}
 ready.store(true,std::memory_order_release);log<<"TRAFFIC v0.18.3 independent installed=1 automatic="<<automatic<<" preview="<<settings.preview<<""<<std::endl;
 return 0;
}
void tick(std::ostream& log){Sample s;unsigned c,e,k,m,p;{std::lock_guard<std::mutex> g(lock);s=last;c=calls;e=eligible;k=known;m=scaled;p=positive;}uint32_t f=0,st=0,pa=0;int stored=-1;rd(0x925E90,f);if(f==6&&rd(0x91E000,st)&&st==s.status&&st>=0x10000&&st<=0xffffa000u&&rd(st+0x1968,pa)&&pa==s.params)rd(st+0x454c,stored);log<<"flow="<<f<<" calls="<<c<<" eligible="<<e<<" known="<<k<<" sampleFlow="<<s.flow<<" sampleMode="<<s.mode<<" sampleContext="<<s.kind<<" rank="<<s.rank<<" params="<<std::hex<<s.params<<std::dec<<" authorized="<<s.authorized<<" level="<<s.level<<" configuredDensity="<<configuredDensity<<" proposed="<<s.proposed<<" storedCandidate="<<stored<<" returned="<<s.returned<<" positive="<<p<<" scaled="<<m<<std::endl;}
}
namespace unified {
int trafficInit(const std::string& path,const rdd::Settings& config,std::ostream& log){return init(path,config,log);}
void trafficTick(std::ostream& log){tick(log);}
}
