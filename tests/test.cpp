#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../src/combat.hpp"
#include <cassert>
#include <vector>
#include <iostream>
using namespace kh;
int main(){
    Scene s{};
    s.mp=s.maxMP=100;
    Magic m;
    int costs=0;
    auto debit=[&](int cost){costs+=cost;s.mp-=cost;return true;};
    assert(m.start(s,0,debit)==Result::NoTarget && !costs);
    s.count=6;
    for(int i=0;i<6;++i) {
        auto& e=s.foes[i];e.handle=u32(i+1);e.hp=10;e.pos.x=float(80+i*120);
    }
    s.foes[4].pos.z=500;
    assert(m.start(s,0,[](int){return false;})==Result::Locked&&!m.cast.active());
    assert(m.start(s,0,debit)==Result::Ready&&costs==16&&s.mp==84);
    assert(m.start(s,1,debit)==Result::Busy&&costs==16);
    std::vector<u32> chain;
    for(int n=0;n<4;n++) m.step(s,150,[&](auto& e,int p){chain.push_back(e.handle);return p==249;});
    assert((chain==std::vector<u32>{1,2,3,4}));
    assert(m.start(s,0,debit)==Result::Recharging);
    s.mp=book[1].mp;
    assert(m.start(s,1,debit)==Result::NoMP&&costs==16);
    for(int i=0;i<spells;++i){
        s.mp=100;
        Magic fresh;
        assert(fresh.start(s,i,debit)==Result::Ready);
        int hits=0;
        for(int n=0;n<600;n++) hits+=fresh.step(s,10,[&](auto& e,int p){
            if(i==2) assert(e.handle!=5);
            if(i==4) assert(n>=64);
            return p==book[i].param;
        });
        assert(hits>0 && !fresh.cast.active() && !fresh.cool[i]);
        std::cout<<book[i].name<<" hits "<<hits<<'\n';
    }
    s.foes[0].hp=0;
    assert(s.nearest({},210)->handle==2);
    assert(!s.nearest({},150));
    assert(!Pos{NAN}.valid());
}
