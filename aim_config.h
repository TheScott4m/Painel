#pragma once
#include <cstdint>
#include <windows.h>
#include <imgui.h>

enum class AimRegion {
    LeftShoulder = 0,
    Head,
    Neck,
    RightShoulder,
    Chest
};

enum class AimKeyMode : int {
    Hold = 0,
    AlwaysOn = 1
};

enum class AimTargetMode : int {
    Distance = 0,
    Crosshair = 1
};

struct AimConfig {
    int activeProfile = 0;
    bool enabled = false;
    AimRegion region = AimRegion::Neck;
    AimTargetMode targetMode = AimTargetMode::Distance;
    AimKeyMode keyMode = AimKeyMode::Hold;
    int aimKey = VK_LBUTTON;
    float fovRadius = 45.0f;
    float maxDistance = 180.0f;
    float smooth = 4.0f;
    bool requireAlive = true;
    bool skipBots = false;
    bool showFov = false;
    ImU32 fovColor = IM_COL32(255, 30, 45, 220);
    bool fovFilled = false;
    ImU32 fovFillColor = IM_COL32(255, 30, 45, 30);
    bool showSnapLine = false;
    ImU32 snapLineColor = IM_COL32(255, 45, 60, 230);
    bool highlightTarget = false;
    ImU32 targetColor = IM_COL32(255, 25, 40, 255);

    bool legitEnabled = false;
    AimRegion legitBone = AimRegion::Neck;
    float legitFov = 40.0f;
    float legitSmooth = 6.0f;
    float legitDistance = 160.0f;
    float legitDelay = 0.0f;
    bool legitPrecision = false;
    bool legitPureLock = false;
    bool legitEasyRelease = false;
    bool legitVisibleOnly = false;
    bool legitRecoilComp = false;
    int legitMode = 0;
    int legitAimMode = 0;
    int legitKey = VK_LBUTTON;
    AimKeyMode legitKeyMode = AimKeyMode::Hold;
    bool legitFovCircle = false;

    bool memoryEnabled = false;
    AimRegion memoryBone = AimRegion::Head;
    float memoryFov = 50.0f;
    float memoryDistance = 50.0f;
    bool memoryPureLock = true;
    bool memoryDynamic = false;
    bool silentMissChance = false;
    bool noHitDelay = false;
    bool instantLock = false;
    bool skipKnocked = false;
    bool skipBotsRage = false;
    bool autoFire = false;
    int memoryKey = VK_LBUTTON;
    AimKeyMode memoryKeyMode = AimKeyMode::Hold;
    bool memoryFovCircle = false;

    bool pureLock = false;
    bool dynamicBone = false;
    bool missChance = false;

    bool noRecoil = false;
    bool fastReload = false;
    bool magicBullet = false;
    bool noSpread = false;

    void SyncActive() {
        if (activeProfile == 0) {
            enabled = legitEnabled;
            region = legitBone;
            fovRadius = (legitMode == 0) ? 450.0f : legitFov;
            maxDistance = legitDistance;
            smooth = legitSmooth;
            aimKey = legitKey;
            keyMode = (legitKey != 0) ? legitKeyMode : AimKeyMode::AlwaysOn;
            showFov = legitFovCircle;
            skipBots = false;
            pureLock = legitPureLock;
            dynamicBone = false;
            missChance = false;
        } else {
            enabled = memoryEnabled;
            region = memoryBone;
            fovRadius = memoryFov;
            maxDistance = memoryDistance;
            smooth = 0.0f;
            aimKey = memoryKey;
            keyMode = (memoryKey != 0) ? memoryKeyMode : AimKeyMode::AlwaysOn;
            showFov = memoryFovCircle;
            skipBots = skipBotsRage;
            pureLock = memoryPureLock;
            dynamicBone = memoryDynamic;
            missChance = silentMissChance;
        }
    }
};
