#pragma once

#include <windows.h>
#include <d3d11.h>
#include <string>
#include <vector>
#include <mutex>
#include <atomic>
#include <cstdint>

struct DiscordProfile {
    std::string username;
    std::string global_name;
    std::string user_id;
    std::string avatar_hash;
    std::string discriminator;
    bool is_discord = false;
};

class DiscordManager {
public:
    static DiscordManager& Get();

    void Initialize();
    std::string GetDisplayName();
    std::string GetHandleName();
    bool IsDiscordDetected() const;
    DiscordProfile GetProfile() const;

    bool ScanProfileNow(DiscordProfile& outPrimary, std::vector<DiscordProfile>* outAllAccounts = nullptr);

    ID3D11ShaderResourceView* GetAvatarTexture(ID3D11Device* device);

private:
    DiscordManager();
    ~DiscordManager();
    DiscordManager(const DiscordManager&) = delete;
    DiscordManager& operator=(const DiscordManager&) = delete;

    void WorkerThread();
    bool TryIPC(DiscordProfile& out);
    bool TrySentry(DiscordProfile& out, std::vector<DiscordProfile>* outAll = nullptr);
    bool TryLevelDB(DiscordProfile& out, std::vector<DiscordProfile>* outAll = nullptr);
    void FallbackWindowsUser(DiscordProfile& out);
    bool DownloadAvatarBytes(const std::string& userId, const std::string& avatarHash, std::vector<uint8_t>& outBytes);

    mutable std::mutex mutex_;
    DiscordProfile profile_;
    std::atomic<bool> initialized_{ false };
    std::atomic<bool> worker_running_{ false };

    std::vector<uint8_t> avatar_png_bytes_;
    std::atomic<bool> avatar_bytes_ready_{ false };
    ID3D11ShaderResourceView* avatar_srv_ = nullptr;
    std::atomic<bool> srv_created_{ false };
};
