#pragma once

// Public static members from KingdomAPI 2215153. Both member names and
// pointer types participate in MSVC name decoration. Only the test host
// exports these classes. The plugin binds them during KAPI_Initialize.
#ifndef KAPI_TEST_EXPORT
#define KAPI_TEST_EXPORT
#endif

class KAPI_TEST_EXPORT AREA {
public:
    struct SET { short Map, Battle, Event; };
    struct INFO { char World, Room, Entrance, Padding; AREA::SET Set; };
    static inline AREA::INFO* Current{};
    static inline bool* IsIn{};
};
static_assert(sizeof(AREA::INFO) == 10);

class KAPI_TEST_EXPORT MENU {
public:
    static inline bool (*isRunning)(){};
};

namespace YS {
class KAPI_TEST_EXPORT SORA {
public:
    static inline char** Sora{};
};
class KAPI_TEST_EXPORT EVENT {
public:
    static inline char** Current{};
};
class KAPI_TEST_EXPORT HARDPAD {
public:
    static inline short* (*Get)(int){};
    enum BUTTONS : short {
        L3 = 2, R3 = 4, UP = 16, RIGHT = 32, DOWN = 64, LEFT = 128
    };
};
class KAPI_TEST_EXPORT MAGIC {
public:
    static inline short (*GetCommand)(int){};
};
}

namespace dk {
class KAPI_TEST_EXPORT INFORMATION {
public:
    static inline void (*openInformationWindow)(const char*){};
};
}
