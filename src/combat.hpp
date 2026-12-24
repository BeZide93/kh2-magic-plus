#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstddef>

namespace kh {
using u32 = std::uint32_t;
using Ptr = std::uintptr_t;
struct Pos {
    float x{}, y{}, z{}, w{1};
    bool valid() const {
        return std::abs(x)<100000 && std::abs(y)<100000 && std::abs(z)<100000;
    }
    float distance2(Pos b) const {
        float a=x-b.x,c=y-b.y,d=z-b.z;
        return a*a+c*c+d*d;
    }
};
struct Actor {
    Ptr ptr{}, sheet{};
    u32 handle{}, id{};
    Pos pos{};
    int hp{}, maxHP{};
};
struct Scene {
    u32 room{};
    Actor player{};
    int mp{}, maxMP{};
    std::array<Actor,80> foes{};
    int count{};
    const Actor* find(u32 handle) const {
        for(int i=0;i<count;++i) if(foes[i].handle==handle) return &foes[i];
        return nullptr;
    }
    const Actor* nearest(Pos from,float range,const u32* skip=nullptr,int n=0) const {
        const Actor* chosen=nullptr;
        float best=range*range;
        for(int i=0;i<count;++i){
            auto& e=foes[i];
            if(e.hp<=0 || !e.handle) continue;
            bool seen=false;
            for(int j=0;j<n;++j) if(skip[j]==e.handle) seen=true;
            const float distance=from.distance2(e.pos);
            if(!seen && distance<=best){chosen=&e;best=distance;}
        }
        return chosen;
    }
};
enum class Pattern { Chain, Ring, Lance, Storm, Nova, Barrage };
struct Spell {
    const char* name;
    Pattern pattern;
    int mp, cooldown, param, hits, spacing;
    float range;
};
// ATKP parameters referenced by the first-tier spell scripts. These are
// independent actions, never indexes into the six native magic slots.
inline constexpr Spell book[] = {
    {"Chain Lightning", Pattern::Chain, 16, 2000, 249, 4, 150, 1050},
    {"Firestorm", Pattern::Storm, 22, 4000, 502, 5, 550, 330},
    {"Ice Lance", Pattern::Lance, 12, 1500, 248, 5, 0, 1400},
    {"Frost Nova", Pattern::Ring, 18, 2400, 248, 8, 0, 520},
    {"Flare", Pattern::Nova, 26, 3500, 502, 7, 0, 1200},
    {"Thunder Rain", Pattern::Barrage, 28, 4500, 249, 6, 350, 1250}
};
inline constexpr int spells=int(sizeof(book)/sizeof(book[0]));
enum class Result { Ready, Busy, NoMP, NoTarget, Locked, Recharging };
struct Cast {
    int index=-1, next{}, remaining{}, seen{};
    float rangeScale=1;
    Pos center{}, origin{};
    u32 visited[16]{};
    bool active() const { return index>=0; }

    bool begin(const Scene& s,int slot,int bonus=0,float scale=1){
        if(slot<0||slot>=spells||active()) return false;
        const auto& skill=book[slot];
        auto first=s.nearest(s.player.pos,skill.range*scale);
        if(!first) return false;
        *this=Cast{};
        index=slot;
        rangeScale=scale;
        remaining=std::min(16,skill.hits+bonus);
        origin=s.player.pos;
        center=(skill.pattern==Pattern::Nova||skill.pattern==Pattern::Lance)?first->pos:origin;
        if(skill.pattern==Pattern::Nova) next=650;
        return true;
    }
    // Never carry a raw engine reference over to the next tick.
    template<class Hit> int tick(const Scene& s,int ms,Hit hit){
        if(!active() || (next-=ms)>0) return 0;
        const Spell& b=book[index];
        int landed=0;
        const bool repeat=b.pattern==Pattern::Storm || b.pattern==Pattern::Barrage;
        if(repeat) center=s.player.pos;
        float radius=b.range*rangeScale;
        if(b.pattern==Pattern::Nova) radius=410*rangeScale;
        if(b.pattern==Pattern::Chain && seen) radius=590*rangeScale;
        int budget=b.pattern==Pattern::Storm?4:(b.spacing?1:remaining);
        if(repeat) seen=0;
        while(budget-->0 && seen<16){
            const Actor* enemy=nullptr;
            if(b.pattern==Pattern::Lance){
                const float dx=center.x-origin.x,dz=center.z-origin.z;
                const float len=std::sqrt(dx*dx+dz*dz);
                for(int j=0;j<s.count;++j){
                    auto& e=s.foes[j];
                    if(e.hp<=0 || e.pos.distance2(origin)>radius*radius) continue;
                    float x=e.pos.x-origin.x,z=e.pos.z-origin.z;
                    if((len<1 ? (x*x+z*z>8100) : (x*dx+z*dz<0 || std::abs(x*dz-z*dx)>90*len))
                       || std::abs(e.pos.y-origin.y)>220) continue;
                    if(std::find(visited,visited+seen,e.handle)!=visited+seen) continue;
                    if(!enemy||e.pos.distance2(origin)<enemy->pos.distance2(origin)) enemy=&e;
                }
            }else enemy=s.nearest(center,radius,visited,seen);
            if(!enemy) break;
            visited[seen++]=enemy->handle;
            if(hit(*enemy,b.param)) ++landed;
            if(b.pattern==Pattern::Chain) center=enemy->pos;
        }
        if(!b.spacing || --remaining<=0 || (b.pattern==Pattern::Chain && !landed)) index=-1;
        else next=b.spacing;
        return landed;
    }
};
struct Magic {
    int selected{},cool[spells]{};
    Cast cast{};
    template<class Spend>
    Result start(const Scene& s,int slot,Spend spend){
        if(slot<0 || slot>=spells) return Result::Locked;
        if(cast.active()) return Result::Busy;
        if(cool[slot]) return Result::Recharging;
        if(s.mp<=book[slot].mp || s.mp>s.maxMP) return Result::NoMP;
        Cast proposal;
        if(!proposal.begin(s,slot)) return Result::NoTarget;
        if(!spend(book[slot].mp)) return Result::Locked;
        cast=proposal;
        cool[slot]=book[slot].cooldown;
        return Result::Ready;
    }
    template<class Hit> int step(const Scene& s,int ms,Hit hit){
        for(int& cd:cool) cd=std::max(0,cd-ms);
        return cast.tick(s,ms,hit);
    }
};
}
