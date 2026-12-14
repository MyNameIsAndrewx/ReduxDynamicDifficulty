#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <fstream>
#include <string>
#include <array>
#include "core/Difficulty.h"
static_assert(sizeof(void*)==4);
namespace unified {
#define DECL(n) int n##Init(const std::string&,const rdd::Settings&,std::ostream&); void n##Tick(std::ostream&);
DECL(trials) DECL(traffic) DECL(performance) DECL(police)
void performanceFastTick();
#undef DECL
}
namespace {
struct Module { const char* name; int(*init)(const std::string&,const rdd::Settings&,std::ostream&); void(*tick)(std::ostream&); };
DWORD WINAPI run(void*) {
 try {
 char exe[MAX_PATH]{}; auto n=GetModuleFileNameA(nullptr,exe,MAX_PATH);if(!n||n>=MAX_PATH)return 1;
 std::string path(exe,n);auto pos=path.find_last_of("\\/");if(pos==std::string::npos||_stricmp(path.substr(pos+1).c_str(),"speed.exe"))return 2;path=path.substr(0,pos+1)+"scripts\\";
 std::ofstream log(path+"ReduxDynamicDifficulty.log",std::ios::trunc);if(!log)return 3;
 log<<"RDD UNIFIED v0.23.7 PPS Population Observer"<<std::endl;
 if(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))!=0x400000)return 4;
 // Reject simultaneous loading of any of our four previous modules.
 for(auto name:{"RDD_Performance_v09.asi","RDD_Police_v10.asi","RDD_TimeTrial_v11.asi","RDD_Traffic_v12.asi"}){
 if(GetFileAttributesA((path+name).c_str())!=INVALID_FILE_ATTRIBUTES||GetModuleHandleA(name)){log<<"REFUSED: legacy module present "<<name<<std::endl;return 5;}}
 auto config=rdd::load(path+"ReduxDynamicDifficulty.ini");
 if(!config.enabled){log<<"DISABLED"<<std::endl;return 0;}
 HMODULE pin=nullptr;if(!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,reinterpret_cast<LPCSTR>(&run),&pin))return 6;

 char diagnosticMode[32]{};

 GetPrivateProfileStringA(
     "Diagnostics","Level","Standard",
     diagnosticMode,sizeof(diagnosticMode),
     (path+"ReduxDynamicDifficulty.ini").c_str()
 );

 DWORD diagnosticInterval=3000;

 if(!_stricmp(diagnosticMode,"Debug"))
     diagnosticInterval=1000;
 else if(!_stricmp(diagnosticMode,"Minimal"))
     diagnosticInterval=10000;

 log<<"DIAGNOSTICS intervalMs="
    <<diagnosticInterval<<std::endl;

 using namespace unified;
 // The call-site patches require startup flow zero, so install these first.
 const std::array<Module,4> mods{{{"TIME",trialsInit,trialsTick},{"TRAFFIC",trafficInit,trafficTick},{"PERFORMANCE",performanceInit,performanceTick},{"POLICE",policeInit,policeTick}}};
 std::array<int,4> status{};
 for(size_t i=0;i<mods.size();++i){log<<"INIT "<<mods[i].name<<std::endl;try{status[i]=mods[i].init(path,config,log);}catch(...){status[i]=99;}log<<"INIT "<<mods[i].name<<" result="<<status[i]<<std::endl;}

 ULONGLONG nextDiagnostic=0;
 ULONGLONG nextFast=0;

 for(;;) {

     const ULONGLONG now=GetTickCount64();

     if(now>=nextFast) {

         nextFast=now+250;

         if(status[2]==0) {

             try {

                 performanceFastTick();

             } catch(...) {

                 log<<"ARS sampler exception"<<std::endl;
             }
         }
     }

     if(now>=nextDiagnostic) {

         nextDiagnostic=now+diagnosticInterval;

         for(size_t i=0;i<mods.size();++i) {

             try {

                 log<<mods[i].name<<" ";
                 mods[i].tick(log);

             } catch(...) {

                 log<<"diagnostic exception"<<std::endl;
             }
         }
     }

     Sleep(20);
 }

 }catch(...){return 99;}
}
}
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID){if(reason==DLL_PROCESS_ATTACH){DisableThreadLibraryCalls(h);HANDLE t=CreateThread(nullptr,0,run,nullptr,0,nullptr);if(t)CloseHandle(t);}return TRUE;}

