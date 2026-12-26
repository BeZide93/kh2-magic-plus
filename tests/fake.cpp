#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include <cstring>
#define KAPI_TEST_EXPORT __declspec(dllexport)
#include "../src/symbols.hpp"
#include "fixture.hpp"

namespace {
Fixture f;
}

extern "C" __declspec(dllexport) Fixture* setup(bool withHud, bool withPad) {
    f = {};
    AREA::IsIn = &f.field;
    AREA::Current = &f.area;
    YS::SORA::Sora = &f.sora;
    YS::EVENT::Current = &f.event;
    MENU::isRunning = [] { return f.menu; };
    YS::HARDPAD::Get = [](int i) -> short* { return i == 0 && !f.noPad ? &f.buttons : nullptr; };
    if (!withPad) YS::HARDPAD::Get = nullptr;
    dk::INFORMATION::openInformationWindow = [](const char* text) {
        ++f.messages;
        strcpy_s(f.message, text);
    };
    if (!withHud) dk::INFORMATION::openInformationWindow = nullptr;
    YS::MAGIC::GetCommand = [](int i) -> short {
        f.queries[f.probes++ % 6] = i;
        return static_cast<short>(i + 1);
    };
    return &f;
}

// Follow the pinned host's MSVC name extraction. Record all requested
// exports so the test can verify them against an independent upstream build.
extern "C" __declspec(dllexport) void* _linkSymbol(const char* raw) {
    std::string name(raw);
    auto begin = name.find("1?") + 1;
    auto end = name.rfind("@@YA");
    if (!begin || end == name.npos || end <= begin || f.linked >= 12) return nullptr;
    name = name.substr(begin, end - begin);
    strcpy_s(f.names[f.linked++], name.c_str());
    auto slot = GetProcAddress(GetModuleHandleW(L"KingdomAPI.dll"), name.c_str());
    return slot ? *reinterpret_cast<void**>(slot) : nullptr;
}
