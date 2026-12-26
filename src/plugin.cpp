#include "kingdomapi.hpp"
#include "combat.hpp"

namespace {
using Pad = YS::HARDPAD;

struct MagicPlus {
    static constexpr auto name = "MagicPlus";
    static constexpr auto modifier = Pad::L3;
    int selected{};
    bool open{};

    bool bind() { return KAPI_LINKSYMBOL(YS::MAGIC::GetCommand); }
    void reset() { *this = {}; }

    void probe() {
        for (int i = 0; i < 6; ++i)
            kapi::log("stock slot=%d command=%d", i, YS::MAGIC::GetCommand(i));
    }

    void step(int, int, unsigned tap, int) {
        if (tap & Pad::UP) {
            open = !open;
            if (!open) { kapi::info("Magic II closed"); return; }
        } else if (!open) return;
        else if (tap & Pad::RIGHT) selected = (selected + 1) % kh::spells;
        else if (tap & Pad::LEFT) selected = (selected + kh::spells - 1) % kh::spells;
        else if (tap & Pad::DOWN) {
            const auto& spell = kh::book[selected];
            kapi::info("Preview   %s\n%d %s   %d.%ds cooldown", spell.name,
                       spell.hits, spell.spacing ? "pulses" : "targets",
                       spell.cooldown / 1000, spell.cooldown / 100 % 10);
            return;
        } else return;
        const auto& spell = kh::book[selected];
        kapi::info("Magic II preview   %d/%d\n%s   %d MP",
                   selected + 1, kh::spells, spell.name, spell.mp);
    }
};

MagicPlus mod;
kapi::Session session;
}

extern "C" {
__declspec(dllexport) int KAPI_TargetGame = 2;
__declspec(dllexport) int KAPI_MinimumVersion = 2;
__declspec(dllexport) int KAPI_Priority = 1;
__declspec(dllexport) const char* KAPI_BinaryLabels = "BeZide93.MagicPlus";

__declspec(dllexport) bool KAPI_Initialize(const char* root) {
    session.start(root, mod);
    // Host 2215153 unloads a rejected binary but retains its Execute pointer.
    // Keep diagnostics loaded and the callback inert if a binding is missing.
    return true;
}

__declspec(dllexport) void KAPI_Execute() {
    if (!kapi::ready) return;
    __try { session.tick(mod); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        kapi::ready = false;
        kapi::log("disabled after callback fault %08lx", GetExceptionCode());
    }
}
}
