#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include "symbols.hpp"

// Keep the non-rerouting wiki template at global scope. The pinned host
// dereferences GetProcAddress without checking for a missing export, so
// preflight the same name before asking the host to resolve its value.
template<auto* T>
static inline decltype(+*T) _linkSymbol() {
    HMODULE host = GetModuleHandleW(L"KingdomAPI.dll");
    if (!host) return nullptr;
    auto link = reinterpret_cast<void* (*)(const char*)>(GetProcAddress(host, "_linkSymbol"));
    if (!link) return nullptr;
    std::string_view raw(__FUNCDNAME__);
    auto marker = raw.find("1?");
    auto end = raw.rfind("@@YA");
    if (marker == raw.npos || end == raw.npos || end <= marker + 1) return nullptr;
    auto name = raw.substr(marker + 1, end - marker - 1);
    char symbol[256]{};
    if (name.size() >= sizeof(symbol)) return nullptr;
    std::memcpy(symbol, name.data(), name.size());
    if (!GetProcAddress(host, symbol)) return nullptr;
    return reinterpret_cast<decltype(+*T)>(link(__FUNCDNAME__));
}

namespace kapi {
inline std::string ini, logPath;
inline bool ready = false, preview = false;

inline void log(const char* fmt, ...) {
    auto file = std::fopen(logPath.c_str(), "a");
    if (!file) return;
    std::fprintf(file, "%llu ", GetTickCount64());
    va_list args;
    va_start(args, fmt);
    std::vfprintf(file, fmt, args);
    va_end(args);
    std::fputc('\n', file);
    std::fclose(file);
}

inline int option(const char* name, int fallback = 0) {
    return static_cast<int>(GetPrivateProfileIntA("Mod", name, fallback, ini.c_str()));
}

inline bool report(const char* name, bool found) {
    log("symbol %s %s", name, found ? "ok" : "missing");
    return found;
}

#define KAPI_LINKSYMBOL(name) kapi::report(#name, (name = _linkSymbol<&name>()) != nullptr)

inline void info(const char* fmt, ...) {
    char text[120]{};
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    log("preview %s", text);
    // Keep Western KH2 message bytes alive beyond the current callback.
    static char messages[32][sizeof(text)]{};
    static unsigned cursor{};
    char* out = messages[cursor++ % 32];
    for (size_t i = 0; ; ++i) {
        char c = text[i];
        if (!c) { out[i] = 0; break; }
        out[i] = static_cast<char>(
            c >= 'A' && c <= 'Z' ? c - 19 : c >= 'a' && c <= 'z' ? c + 57 :
            c >= '0' && c <= '9' ? c + 96 : c == '/' ? 75 : c == ':' ? 82 :
            c == '-' ? 84 : c == '.' ? 79 : c == '\n' ? 2 : 1);
    }
    dk::INFORMATION::openInformationWindow(out);
}

struct Session {
    int world = -1, room = -1;
    char* player{};
    bool paused{}, armed{};
    unsigned held{};
    ULONGLONG last{};

    template<class Mod>
    void start(const char* root, Mod& mod) {
        ready = preview = false;
        *this = {};
        mod = Mod{};
        if (!root || !*root) return;
        auto base = std::string(root) + "\\dll\\kingdomapi\\" + Mod::name;
        ini = base + ".ini";
        logPath = base + ".log";
        log("%s 0.2.0 KingdomAPI v2", Mod::name);
        bool ok = KAPI_LINKSYMBOL(AREA::IsIn);
        ok &= KAPI_LINKSYMBOL(AREA::Current);
        ok &= KAPI_LINKSYMBOL(YS::SORA::Sora);
        ok &= KAPI_LINKSYMBOL(YS::EVENT::Current);
        ok &= KAPI_LINKSYMBOL(MENU::isRunning);
        ok &= KAPI_LINKSYMBOL(YS::HARDPAD::Get);
        bool hud = KAPI_LINKSYMBOL(dk::INFORMATION::openInformationWindow);
        ok &= mod.bind();
        preview = ok && hud && option("Preview") == 1;
        ready = ok;
        log("mode=%s", !ok ? "inactive" : preview ? "preview" : "diagnostic");
    }

    template<class Mod>
    void tick(Mod& mod) {
        using Pad = YS::HARDPAD;
        if (!*AREA::IsIn || !*YS::SORA::Sora) {
            if (player) {
                log("leave field");
                mod.reset();
                *this = {};
            }
            return;
        }
        auto area = AREA::Current;
        int w = static_cast<unsigned char>(area->World);
        int r = static_cast<unsigned char>(area->Room);
        if (w != world || r != room || player != *YS::SORA::Sora) {
            mod.reset();
            world = w;
            room = r;
            player = *YS::SORA::Sora;
            armed = false;
            log("field world=%d room=%d", w, r);
        }
        bool blocked = *YS::EVENT::Current || MENU::isRunning();
        if (paused != blocked) log("blocked=%d", blocked);
        paused = blocked;
        short* pad = blocked ? nullptr : Pad::Get(0);
        if (!pad) { armed = false; return; }
        const unsigned down = static_cast<unsigned short>(*pad);
        const auto now = GetTickCount64();
        // Ignore held buttons and wall time on entry, resume or reconnect.
        unsigned tap = armed ? down & ~held : 0;
        int dt = armed ? static_cast<int>(std::min<ULONGLONG>(now - last, 100)) : 0;
        held = down;
        last = now;
        armed = true;
        if ((down & (Pad::L3 | Pad::R3)) != Mod::modifier) tap = 0;
        if (tap & Pad::UP) mod.probe();
        if (preview) mod.step(w, r, tap, dt);
    }
};
}
