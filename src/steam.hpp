#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <Xinput.h>
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <initializer_list>
#include <string>
#include "combat.hpp"
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"Xinput9_1_0.lib")
namespace kh {
using Byte=unsigned char;
using Word=std::uint64_t;
inline Ptr base;
inline std::string folder,config,logPath;
inline bool supported=false,active=false;
inline void log(const char* fmt,...){
    FILE* f=std::fopen(logPath.c_str(),"a");
    if(!f) return;
    std::fprintf(f,"%llu ",(unsigned long long)GetTickCount64());
    va_list args;
    va_start(args,fmt);std::vfprintf(f,fmt,args);va_end(args);
    std::fputc('\n',f);std::fclose(f);
}
inline int option(const char* key,int fallback=0){
    return int(GetPrivateProfileIntA("Mod",key,fallback,config.c_str()));
}
inline bool accessible(Ptr p,size_t size,bool write=false){
    MEMORY_BASIC_INFORMATION m{};
    if(!p||!VirtualQuery(reinterpret_cast<const void*>(p),&m,sizeof(m))||
       m.State!=MEM_COMMIT || (m.Protect&(PAGE_NOACCESS|PAGE_GUARD))) return false;
    if(write && !(m.Protect&(PAGE_READWRITE|PAGE_WRITECOPY))) return false;
    return size<=m.RegionSize && p-Ptr(m.BaseAddress)<=m.RegionSize-size;
}
template<class T> T read(Ptr p){
    T v{};
    std::memcpy(&v,reinterpret_cast<void*>(p),sizeof(T));
    return v;
}
template<class T> T at(Ptr rva){return read<T>(base+rva);}
inline bool matches(Ptr rva,std::initializer_list<Byte> bytes){
    bool ok=accessible(base+rva,bytes.size()) &&
        !std::memcmp(reinterpret_cast<void*>(base+rva),bytes.begin(),bytes.size());
    if(!ok) log("unsupported instruction at %llx",(unsigned long long)rva);
    return ok;
}
inline Ptr decode(u32 h){
    if(!(h&0x80000000u)) return 0;
    Ptr block=at<Ptr>(0x2B0D720+8*((h>>25)&63));
    if(!block||(block&0x1ffffff)) return 0;
    return block|(h&0x1ffffff);
}
using Trap=void(*)(Word*);
inline Trap trap(int i,u32 flags){
    Ptr table=at<Ptr>(0x753490+16);
    Ptr e=table+16*i;
    if(table<base || table>base+0x2b0d720 || !accessible(e,16)) return nullptr;
    Ptr fn=read<Ptr>(e);
    if(fn<base+0x1000||fn>=base+0x579000 || read<u32>(e+8)!=flags) return nullptr;
    return reinterpret_cast<Trap>(fn);
}
inline Trap createAttack,strike,releaseAttack;
inline bool profile(){
    if(!GetModuleHandleA("steam_api64.dll")) return false;
    auto dos=reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    auto nt=reinterpret_cast<IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
    log("exe stamp=%x size=%x",unsigned(nt->FileHeader.TimeDateStamp),unsigned(nt->OptionalHeader.SizeOfImage));
    if(nt->OptionalHeader.SizeOfImage<0x2B0D920) return false;
    for(Ptr off:{0x717008,0x7435D0,0x753490,0x9BA8D0,0x9BA928,0xB65210,0x2A0FF68,0x2A10420,
                 0x2A171C8,0x2A23598,0x2A23950,0x2B0D720,0x716884,0x2A0F830,0x2A0F7DC})
        if(!accessible(base+off,off==0x2B0D720?512:32)) return false;
    if(!matches(0x17B710,{0x40,0x53,0x48,0x83,0xEC,0x20,0x48,0x8B,0xD9}) ||
       !matches(0x4AD270,{0x85,0xC9,0x75,0x03,0x33,0xC0,0xC3}) ||
       !matches(0x3BA720,{0x40,0x53,0x48,0x83,0xEC,0x20,0x48,0x8B,0xD9})) return false;
    createAttack=trap(10,0x40000004);
    strike=trap(17,4);
    releaseAttack=trap(13,1);
    log("VM new=%d strike=%d release=%d",!!createAttack,!!strike,!!releaseAttack);
    return createAttack && strike && releaseAttack;
}
#ifdef KH_TEST_SCENE
inline bool valid(Ptr p){return p!=0;}
#else
inline bool valid(Ptr p){
    return reinterpret_cast<bool(*)(Ptr)>(base+0x3BA720)(p);
}
#endif
inline bool sheetValid(Ptr p){
    return p>=base+0x2A17290 && p<base+0x2A23810 && (p-base-0x2A17290)%0x278==0
        && accessible(p,0x278);
}
inline bool actor(Ptr p,Actor& a){
    auto h=read<u32>(p+4);
    auto sheet=read<Ptr>(p+0x5C0);
    auto row=read<Ptr>(p+0x918);
    if(decode(h)!=p || !sheetValid(sheet)||!accessible(row,16)||
       !(read<u32>(p+0x9B8)&2) || !valid(p)) return false;
    a={p,sheet,h,read<u32>(row),read<Pos>(p+0x670),read<int>(sheet),read<int>(sheet+4)};
    return a.pos.valid()&&a.maxHP>0&&a.maxHP<1000000&&a.hp<=a.maxHP;
}
enum class State { Away, Paused, Invalid, Ready };
inline const char* rejected="none";
inline State reject(const char* check){
    if(std::strcmp(rejected,check)!=0) log("capture rejected: %s",check);
    rejected=check;return State::Invalid;
}
inline State capture(Scene& s){
    if(!at<Byte>(0x9BA8D0)||at<Byte>(0x717008)==255||at<Ptr>(0x9BA928)) return State::Away;
    s.room=at<unsigned short>(0x717008);
    if(at<u32>(0x716884)!=1||at<Byte>(0x7435D0)!=255||at<u32>(0xB65210)==3) return State::Paused;
    Ptr head=at<Ptr>(0x2A171C8);
    if(!accessible(head,0xA98)) return reject("no actor list");
    if(!actor(head,s.player)) return reject("player handle, sheet, flags or actor validity");
    if(s.player.hp<=0) return reject("player HP");
    if(s.player.sheet!=base+0x2A23598) return reject("unexpected player sheet");
    if(head!=at<Ptr>(0x2A10420)) return reject("player is not spawn trigger");
    s.mp=read<int>(s.player.sheet+0x180);
    s.maxMP=read<int>(s.player.sheet+0x184);
    Ptr p=head;
    for(int n=0;p && n<512;++n){
        if(!accessible(p,0xA98)) return reject("actor memory");
        if(p!=head&&read<u32>(p+0x4DC)==2&&s.count<80 && actor(p,s.foes[s.count])) ++s.count;
        auto next=read<u32>(p+0xA90);
        p=decode(next);
        if(next && !p) return reject("next handle");
    }
    if(p) return reject("actor cycle or list limit");
    rejected="none";
    return State::Ready;
}
inline void info(const char* fmt,...){
    char line[120]{};
    va_list args;va_start(args,fmt);std::vsnprintf(line,sizeof line,fmt,args);va_end(args);
    log("HUD %s",line);
    static Byte queue[32][120]{};
    static unsigned cursor=0;
    Byte* out=queue[cursor++%32];
    for(size_t i=0;;++i){
        char c=line[i];
        if(!c){out[i]=0;break;}
        out[i]=Byte(c>='A'&&c<='Z'?c-19:c>='a'&&c<='z'?c+57:c>='0'&&c<='9'?c+96:
                    c=='/'?75:c==':'?82:c=='-'?84:c=='.'?79:c=='\n'?2:1);
    }
    reinterpret_cast<void(*)(const Byte*)>(base+0x17B710)(out);
}
inline bool current(const Actor& a){
    return accessible(a.ptr,0xA98) && decode(a.handle)==a.ptr &&
        read<u32>(a.ptr+4)==a.handle && read<Ptr>(a.ptr+0x5C0)==a.sheet &&
        sheetValid(a.sheet) && read<int>(a.sheet)>0 && valid(a.ptr);
}
inline bool spend(const Scene& s,int cost){
    Ptr p=s.player.sheet+0x180;
    if(!current(s.player)||!accessible(p,4,true)||s.maxMP>9999||s.mp<=cost||cost<1) return false;
    return InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(p),s.mp-cost,s.mp)==s.mp;
}
inline bool hit(const Scene& s,const Actor& e,int param){
    if(!supported||!current(e)||!current(s.player)||read<u32>(e.ptr+0x4DC)!=2) return false;
    if(createAttack!=trap(10,0x40000004)||strike!=trap(17,4)||releaseAttack!=trap(13,1)){
        supported=false;log("VM table changed");return false;
    }
    constexpr Word addr=0x5244414000000000ULL,integer=0x544E494000000000ULL;
    Word init[4]={addr|s.player.handle,integer|u32(param),integer|0xffffffffu,integer|1};
    const int before=read<int>(e.sheet);
    createAttack(init);
    const u32 attack=u32(init[0]);
    if(!attack||!accessible(decode(attack),16)){
        log("invalid attack result, disabled");supported=false;return false;
    }
    Word args[4]={addr|attack,addr|e.handle,integer,integer};
    strike(args);
    Word release[1]={addr|attack};
    releaseAttack(release);
    int after=current(e)?read<int>(e.sheet):-1;
    log("ATKP=%d target=%u hpBefore=%d hpAfter=%d",param,e.id,before,after);
    return true;
}
struct Controls {
    bool toggle{},prev{},next{},accept{},cancel{},aux{},extra{},status{};
};
inline Controls keys(bool run){
    static unsigned last=0;
    DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
    if(pid!=GetCurrentProcessId()){last=~0u;return {};}
    XINPUT_STATE st{};
    auto key=[](int k){return (GetAsyncKeyState(k)&0x8000)!=0;};
    int pad=XInputGetState(0,&st)==ERROR_SUCCESS?st.Gamepad.wButtons:0;
    int mask=run?XINPUT_GAMEPAD_RIGHT_THUMB:XINPUT_GAMEPAD_LEFT_THUMB;
    const bool chord=(pad&mask)!=0;
    const int codes[]={run?VK_F8:VK_F6,VK_LEFT,VK_RIGHT,VK_RETURN,VK_ESCAPE,'R','B',VK_F7};
    const int buttons[]={XINPUT_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_RIGHT,
        XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_B,XINPUT_GAMEPAD_X,XINPUT_GAMEPAD_Y,XINPUT_GAMEPAD_A};
    unsigned down=0;
    for(int i=0;i<8;i++) if(key(codes[i])||(chord&&(pad&buttons[i]))) down|=1u<<i;
    unsigned tap=down&~last;last=down;
    return {bool(tap&1),bool(tap&2),bool(tap&4),bool(tap&8),bool(tap&16),bool(tap&32),bool(tap&64),bool(tap&128)};
}
inline void setup(const char* mod,const char* name){
    base=Ptr(GetModuleHandleW(nullptr));
    folder=std::string(mod)+"\\dll\\kingdomapi\\";
    config=folder+name+".ini";logPath=folder+name+".log";
    active=option("EnableGameplay")==1;
    log("start %s 0.1.0 KAPI 2 gameplay=%d wine=%d",name,active,
        !!GetProcAddress(GetModuleHandleA("ntdll.dll"),"wine_get_version"));
    supported=profile();
    log("Steam profile %s",supported?"matched":"unsupported - inactive");
}
}
