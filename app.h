#pragma once
#include "aim_config.h"
#include <string>

class App {
public:
    bool IsConnected() const { return connected_; }
    void Restart() { connected_ = true; }
    std::string GetStatus() const { return connected_ ? "Connected" : "Standby"; }
    AimConfig& EditAimConfig() { return aimConfig_; }
    const AimConfig& GetAimConfig() const { return aimConfig_; }

private:
    bool connected_ = false;
    AimConfig aimConfig_{};
};
