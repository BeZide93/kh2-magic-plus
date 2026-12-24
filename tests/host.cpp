#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <filesystem>
int main(int argc,char** argv){
    if(argc!=2) return 1;
    auto dll=LoadLibraryA(argv[1]);
    if(!dll) return 2;
    for(auto key:{"KAPI_TargetGame","KAPI_MinimumVersion"}){
        auto n=reinterpret_cast<int*>(GetProcAddress(dll,key));
        if(!n||*n!=2) return 3;
    }
    auto init=reinterpret_cast<bool(*)(const char*)>(GetProcAddress(dll,"KAPI_Initialize"));
    auto tick=reinterpret_cast<void(*)()>(GetProcAddress(dll,"KAPI_Execute"));
    if(!init||!tick) return 4;
    std::filesystem::create_directories("dll/kingdomapi");
    if(!init(std::filesystem::current_path().string().c_str())) return 5;
    for(int i=0;i<60;++i) tick();
    FreeLibrary(dll);
}
