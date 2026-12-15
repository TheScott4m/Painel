#pragma once
#include <cstdint>
#include <imgui.h>

struct EspOptions {
    bool boxes = false;
    bool cornerBoxes = false;
    bool lines = false;
    bool names = false;
    bool health = false;
    bool skeleton = false;
    bool distance = false;
    bool chams = false;
    bool radar = false;
    bool streamMode = false;
    bool headDot = false;
    bool enemyWarning = false;
    bool aliveCount = false;
};

struct EspColors {
    ImU32 box = IM_COL32(255, 25, 45, 240);
    ImU32 line = IM_COL32(255, 40, 60, 200);
    ImU32 name = IM_COL32(255, 255, 255, 255);
    ImU32 skeleton = IM_COL32(255, 255, 255, 220);
    ImU32 distance = IM_COL32(220, 220, 220, 255);
    ImU32 headDot = IM_COL32(255, 25, 45, 255);
};
