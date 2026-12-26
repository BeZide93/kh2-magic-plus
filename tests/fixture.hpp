#pragma once
struct Fixture {
    bool field{}, menu{}, noPad{};
    char* sora{};
    char* event{};
    short buttons{};
    AREA::INFO area{};
    int linked{}, probes{}, messages{};
    int queries[6]{};
    char names[12][256]{};
    char message[120]{};
};
