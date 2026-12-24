#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "../src/steam.hpp"
#include <vector>
using namespace kh;
template<class T> void put(Ptr p,T value){
    std::memcpy(reinterpret_cast<void*>(p),&value,sizeof(value));
}
int main(){
    // Fake image and two actor rows. No game calls, no live target process.
    std::vector<Byte> image(0x2B0E000);
    base=Ptr(image.data());
    std::vector<Byte> area(0x2010000);
    Ptr block=(Ptr(area.data())+0x1ffffff)&~Ptr(0x1ffffff);
    Ptr hero=block+0x3000,foe=block+0x6000;
    put(base+0x2B0D720,block);
    constexpr u32 h=0x80003000,f=0x80006000;
    assert(decode(h)==hero && !decode(0)&&!decode(0x82000000));
    put(base+0x9BA8D0,Byte(1));put(base+0x717008,0x0204);
    put(base+0x716884,1);put(base+0x7435D0,Byte(255));
    put(base+0x2A10420,hero);put(base+0x2A171C8,hero);
    auto make=[](Ptr actorPtr,u32 handle,Ptr sheet,u32 id){
        put(actorPtr+4,handle);put(actorPtr+0x5C0,sheet);
        put(actorPtr+0x918,actorPtr+0xC00);put(actorPtr+0xC00,id);
        put(actorPtr+0x9B8,2);put(actorPtr+0x670,Pos{80,25,40});
        put(sheet,100);put(sheet+4,100);
    };
    make(hero,h,base+0x2A23598,84);make(foe,f,base+0x2A17290,302);
    put(base+0x2A23598+0x180,48);put(base+0x2A23598+0x184,100);
    put(foe+0x4DC,2);put(hero+0xA90,f);
    Scene s{};
    assert(capture(s)==State::Ready&&s.count==1&&s.mp==48&&s.room==0x0204);
    assert(spend(s,12)&&!spend(s,12));
    assert(read<int>(s.player.sheet+0x180)==36);
    put(base+0x7435D0,Byte(10));Scene paused{};
    assert(capture(paused)==State::Paused);
    put(base+0x7435D0,Byte(255));put(foe+0xA90,0x82000000u);
    Scene invalid{};assert(capture(invalid)==State::Invalid);
    put(foe+0xA90,0u);
    put(base+0x9BA928,Ptr(1));Scene loading{};assert(capture(loading)==State::Away);
    put(base+0x9BA928,Ptr(0));
}
