#include "steam.hpp"
using namespace kh;
namespace {
Magic magic;
bool open=false;
u32 room=0,player=0;
void menu(const Scene& scene){
    const auto& b=book[magic.selected];
    info("Magic II  %d/%d   %s\n%d MP / %d    Cooldown %d.%ds",magic.selected+1,spells,b.name,
         b.mp,scene.mp,magic.cool[magic.selected]/1000,(magic.cool[magic.selected]/100)%10);
}
void step(const Scene& s,Controls input,int dt){
    if(input.toggle){
        open=!open;
        if(open) menu(s);
        else info("Magic II closed");
    }
    if(open){
        if(input.cancel) {open=false;info("Magic II closed");}
        else if(input.prev||input.next){
            magic.selected=(magic.selected+(input.next?1:spells-1))%spells;
            menu(s);
        }else if(input.accept){
            auto& b=book[magic.selected];
            const Result result=magic.start(s,magic.selected,[&](int cost){return spend(s,cost);});
            if(result==Result::Ready){
                log("cast %s mp=%d cost=%d",b.name,s.mp,b.mp);
                info("%s   %d MP",b.name,s.mp-b.mp);
                open=false;
            }else{
                constexpr const char* reasons[]={"Ready","Casting","Need more MP","No target","Unavailable","Recharging"};
                info("Magic II   %s",reasons[int(result)]);
            }
        }
    }
    magic.step(s,dt,[&](const Actor& e,int id){return supported&&hit(s,e,id);});
}
void tick(){
    static auto last=GetTickCount64();
    auto now=GetTickCount64();
    int dt=int(std::min<ULONGLONG>(now-last,100));last=now;
    Scene s{};
    auto state=capture(s);
    static int previous=-1;
    if(previous!=int(state)||s.room!=room){
        log("state=%d room=%04x foes=%d mp=%d/%d",int(state),s.room,s.count,s.mp,s.maxMP);
        previous=int(state);
    }
    auto input=keys(false);
    if(state==State::Away||room!=s.room||(state==State::Ready&&player!=s.player.handle)){
        magic={};open=false;room=s.room;player=s.player.handle;
    }
    if(state!=State::Ready){open=false;magic.cast={};return;}
    if(!active){
        if(input.toggle) log("diagnostic: menu request, foes=%d mp=%d/%d",s.count,s.mp,s.maxMP);
        return;
    }
    step(s,input,dt);
}
}
extern "C" {
__declspec(dllexport) int KAPI_TargetGame=2;
__declspec(dllexport) int KAPI_MinimumVersion=2;
__declspec(dllexport) int KAPI_Priority=10;
__declspec(dllexport) const char* KAPI_BinaryLabels="BeZide93.MagicPlus";
__declspec(dllexport) bool KAPI_Initialize(const char* root){
    setup(root,"MagicPlus");return true;
}
__declspec(dllexport) void KAPI_Execute(){
    if(!supported) return;
    __try {tick();}
    __except(EXCEPTION_EXECUTE_HANDLER){supported=false;log("game callback fault %08lx; disabled",GetExceptionCode());}
}
}
