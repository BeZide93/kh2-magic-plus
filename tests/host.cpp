#ifdef NDEBUG
#undef NDEBUG
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include "../src/symbols.hpp"
#include "fixture.hpp"

namespace fs = std::filesystem;
using Pad = YS::HARDPAD;
constexpr auto modifier = Pad::L3;
constexpr auto other = Pad::R3;
constexpr int expected[] = {0, 1, 2, 3, 4, 5};
constexpr int count = 6;
constexpr auto name = "MagicPlus";

int main(int argc, char** argv) {
    assert(argc == 3 || argc == 4);
    auto root = fs::absolute("test-mod");
    fs::create_directories(root / "dll/kingdomapi");
    auto path = root / "dll/kingdomapi" / name;
    auto ini = path.string() + ".ini";
    auto log = path.string() + ".log";
    fs::remove(log);
    std::ofstream(ini) << "[Mod]\nEnableGameplay=1\n";

    auto dll = LoadLibraryA(argv[1]);
    assert(dll);
    auto symbol = [dll](const char* key) {
        auto p = GetProcAddress(dll, key);
        assert(p);
        return p;
    };
    assert(*reinterpret_cast<int*>(symbol("KAPI_TargetGame")) == 2);
    assert(*reinterpret_cast<int*>(symbol("KAPI_MinimumVersion")) == 2);
    assert(*reinterpret_cast<int*>(symbol("KAPI_Priority")) == 1);
    assert(*reinterpret_cast<const char**>(symbol("KAPI_BinaryLabels")) == std::string("BeZide93.") + name);
    auto init = reinterpret_cast<bool (*)(const char*)>(symbol("KAPI_Initialize"));
    auto tick = reinterpret_cast<void (*)()>(symbol("KAPI_Execute"));
    auto start = [&] { assert(init(root.string().c_str())); tick(); };
    start(); // no host
    auto mock = LoadLibraryA(argv[2]);
    assert(mock);
    auto setup = reinterpret_cast<Fixture* (*)(bool, bool)>(GetProcAddress(mock, "setup"));
    assert(setup);
    char hero{};
    auto field = [&](bool hud, bool pad) {
        auto f = setup(hud, pad);
        f->field = true;
        f->area.World = 4;
        f->area.Room = 2;
        f->sora = &hero;
        start();
        assert(f->linked == 8);
        return f;
    };
    auto f = field(true, false);
    auto press = [&](int mask) { f->buttons = static_cast<short>(mask); tick(); };
    constexpr int toggle = modifier | Pad::UP;
    press(toggle);
    assert(!f->probes && !f->messages);

    f = field(true, true);
    press(toggle);
    press(toggle);
    assert(f->probes == count && !f->messages);
    for (int i = 0; i < count; ++i) assert(f->queries[i] == expected[i]);
    assert(WritePrivateProfileStringA("Mod", "Preview", "1", ini.c_str()));
    f = field(false, true);
    press(toggle);
    assert(f->probes == count && !f->messages);

    f = field(true, true);
    for (int gate = 0; gate < 5; ++gate) {
        f->field = gate != 0;
        f->sora = gate == 1 ? nullptr : &hero;
        f->menu = gate == 2;
        f->event = gate == 3 ? &hero : nullptr;
        f->noPad = gate == 4;
        press(0);
        press(toggle);
        f->field = true;
        f->sora = &hero;
        f->menu = f->noPad = false;
        f->event = nullptr;
        press(toggle);
    }
    press(0);
    press(other | Pad::UP);
    press(0);
    press(toggle | other);
    assert(!f->messages && !f->probes);
    press(0);
    press(toggle);
    press(toggle);
    assert(f->messages == 1 && f->probes == count && *f->message);
    std::string first(f->message);
    press(modifier | Pad::RIGHT);
    assert(f->messages == 2 && f->message != first);
    press(modifier | Pad::LEFT);
    assert(f->messages == 3 && f->message == first);
    press(modifier | Pad::DOWN);
    assert(f->messages == 4);
    auto shown = f->messages;
    f->area.Room = 17;
    press(toggle);
    press(0);
    press(modifier | Pad::DOWN);
    assert(f->messages == shown);
    char replacement{};
    press(0);
    press(toggle);
    assert(f->messages == shown + 1);
    f->sora = &replacement;
    press(0);
    press(modifier | Pad::DOWN);
    assert(f->messages == shown + 1);
    assert(!fs::exists(path.string() + ".sav"));
    std::ifstream in(log);
    std::string history((std::istreambuf_iterator<char>(in)), {});
    for (auto line : {"mode=inactive", "mode=diagnostic", "mode=preview", "field world=4 room=17"})
        assert(history.find(line) != history.npos);
    assert(history.find("fault") == history.npos);

    Fixture result = *f;
    assert(FreeLibrary(dll));
    assert(FreeLibrary(mock));
    if (argc == 4) {
        // Map the real host solely for its export directory. Never run its
        // game-specific initializers or invoke its code in this process.
        assert(!GetModuleHandleA("KingdomAPI.dll"));
        auto ref = LoadLibraryExA(argv[3], nullptr, DONT_RESOLVE_DLL_REFERENCES);
        assert(ref);
        assert(GetProcAddress(ref, "_linkSymbol"));
        for (int i = 0; i < result.linked; ++i) {
            std::cout << "Checking " << result.names[i] << std::endl;
            assert(GetProcAddress(ref, result.names[i]));
        }
        FreeLibrary(ref);
    }
}
