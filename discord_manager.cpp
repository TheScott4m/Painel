#include "discord_manager.h"
#include "logo_texture.h"

#include <windows.h>
#include <wininet.h>
#include <thread>
#include <vector>
#include <string>
#include <algorithm>
#include <cctype>

#pragma comment(lib, "wininet.lib")

namespace {

std::string ExtractJsonString(const std::string& json, const std::string& key) {
    std::string keyPatterns[] = {
        "\"" + key + "\"",
        "\\\"" + key + "\\\""
    };

    for (const auto& kp : keyPatterns) {
        size_t pos = 0;
        while ((pos = json.find(kp, pos)) != std::string::npos) {
            pos += kp.length();
            while (pos < json.length() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == ':' || json[pos] == '\\')) {
                pos++;
            }
            if (pos < json.length() && json[pos] == '"') {
                pos++;
                size_t end = json.find('"', pos);
                if (end != std::string::npos && end > pos) {
                    std::string val = json.substr(pos, end - pos);
                    if (!val.empty() && val != "null" && val != "undefined") {
                        return val;
                    }
                }
            } else if (pos < json.length() && (isdigit(static_cast<unsigned char>(json[pos])) || json[pos] == '-')) {
                size_t end = pos;
                while (end < json.length() && isdigit(static_cast<unsigned char>(json[end]))) {
                    end++;
                }
                if (end > pos) {
                    return json.substr(pos, end - pos);
                }
            }
        }
    }
    return "";
}

bool IsValidDiscordUsername(const std::string& s) {
    if (s.length() < 2 || s.length() > 32) return false;
    if (s == "username" || s == "user" || s == "null" || s == "undefined" || s == "default") return false;
    for (char c : s) {
        unsigned char uc = static_cast<unsigned char>(c);
        if (uc < 32 || c == '"' || c == '\\' || c == '{' || c == '}' || c == '<' || c == '>') {
            return false;
        }
    }
    return true;
}

}

DiscordManager& DiscordManager::Get() {
    static DiscordManager instance;
    return instance;
}

DiscordManager::DiscordManager() {

    char winUser[256] = {};
    DWORD sz = sizeof(winUser);
    if (GetUserNameA(winUser, &sz) && winUser[0]) {
        profile_.username = winUser;
    } else {
        profile_.username = "User";
    }
    profile_.global_name = profile_.username;
    profile_.is_discord = false;
}

DiscordManager::~DiscordManager() {
    if (avatar_srv_) {
        avatar_srv_->Release();
        avatar_srv_ = nullptr;
    }
}

void DiscordManager::Initialize() {
    bool expected = false;
    if (!initialized_.compare_exchange_strong(expected, true)) {
        return;
    }

    std::thread([this]() {
        this->WorkerThread();
    }).detach();
}

std::string DiscordManager::GetDisplayName() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!profile_.global_name.empty()) {
        return profile_.global_name;
    }
    if (!profile_.username.empty()) {
        return profile_.username;
    }
    return "User";
}

std::string DiscordManager::GetHandleName() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (profile_.is_discord) {
        if (!profile_.discriminator.empty() && profile_.discriminator != "0") {
            return profile_.username + "#" + profile_.discriminator;
        }
        return "@" + profile_.username;
    }
    return "User";
}

bool DiscordManager::IsDiscordDetected() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return profile_.is_discord;
}

DiscordProfile DiscordManager::GetProfile() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return profile_;
}

bool DiscordManager::ScanProfileNow(DiscordProfile& outPrimary, std::vector<DiscordProfile>* outAllAccounts) {
    auto addUnique = [&](const DiscordProfile& p) {
        if (!outAllAccounts || !p.is_discord) return;
        for (const auto& existing : *outAllAccounts) {
            if ((!p.user_id.empty() && existing.user_id == p.user_id) ||
                (!p.username.empty() && existing.username == p.username && existing.user_id.empty() && p.user_id.empty())) {
                return;
            }
        }
        outAllAccounts->push_back(p);
    };

    DiscordProfile ipcProf;
    bool hasIpc = TryIPC(ipcProf);
    if (hasIpc) addUnique(ipcProf);

    DiscordProfile sentryProf;
    bool hasSentry = false;
    if (!hasIpc || outAllAccounts != nullptr) {
        std::vector<DiscordProfile> sentryList;
        hasSentry = TrySentry(sentryProf, outAllAccounts ? &sentryList : nullptr);
        if (hasSentry) addUnique(sentryProf);
        for (const auto& sp : sentryList) addUnique(sp);
    }

    DiscordProfile ldbProf;
    bool hasLdb = false;
    if ((!hasIpc && !hasSentry) || outAllAccounts != nullptr) {
        std::vector<DiscordProfile> ldbList;
        hasLdb = TryLevelDB(ldbProf, outAllAccounts ? &ldbList : nullptr);
        if (hasLdb) addUnique(ldbProf);
        for (const auto& lp : ldbList) addUnique(lp);
    }

    if (hasIpc) {
        outPrimary = ipcProf;
    } else if (hasSentry) {
        outPrimary = sentryProf;
    } else if (hasLdb) {
        outPrimary = ldbProf;
    } else {
        FallbackWindowsUser(outPrimary);
    }

    if (outPrimary.is_discord) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!profile_.is_discord || (profile_.user_id.empty() && !outPrimary.user_id.empty())) {
            profile_ = outPrimary;
        }
    }
    return outPrimary.is_discord;
}

ID3D11ShaderResourceView* DiscordManager::GetAvatarTexture(ID3D11Device* device) {
    if (srv_created_.load(std::memory_order_acquire)) {
        return avatar_srv_;
    }

    if (!avatar_bytes_ready_.load(std::memory_order_acquire) || !device) {
        return nullptr;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    if (avatar_srv_) {
        return avatar_srv_;
    }

    if (!avatar_png_bytes_.empty()) {
        UINT w = 0, h = 0;
        HRESULT hr = CreateSrvFromPngMemory(device, avatar_png_bytes_.data(), avatar_png_bytes_.size(), &avatar_srv_, w, h);
        if (SUCCEEDED(hr) && avatar_srv_) {
            srv_created_.store(true, std::memory_order_release);
            return avatar_srv_;
        }
    }

    return nullptr;
}

void DiscordManager::WorkerThread() {
    worker_running_.store(true);
    DiscordProfile foundProfile;

    bool ok = TryIPC(foundProfile);

    if (!ok) {
        ok = TrySentry(foundProfile);
    }

    if (!ok) {
        ok = TryLevelDB(foundProfile);
    }

    if (!ok) {
        FallbackWindowsUser(foundProfile);
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);
        profile_ = foundProfile;
    }

    if (foundProfile.is_discord && !foundProfile.user_id.empty() && !foundProfile.avatar_hash.empty()) {
        std::vector<uint8_t> pngBytes;
        if (DownloadAvatarBytes(foundProfile.user_id, foundProfile.avatar_hash, pngBytes)) {
            std::lock_guard<std::mutex> lock(mutex_);
            avatar_png_bytes_ = std::move(pngBytes);
            avatar_bytes_ready_.store(true, std::memory_order_release);
        }
    }

    worker_running_.store(false);
}

bool DiscordManager::TryIPC(DiscordProfile& out) {
    for (int i = 0; i < 10; ++i) {
        std::string pipeName = "\\\\.\\pipe\\discord-ipc-" + std::to_string(i);
        HANDLE hPipe = CreateFileA(pipeName.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        if (hPipe == INVALID_HANDLE_VALUE) continue;

        std::string payload = "{\"v\":1,\"client_id\":\"383226320970055681\"}";
        uint32_t opcode = 0;
        uint32_t length = static_cast<uint32_t>(payload.length());

        DWORD written = 0;
        if (!WriteFile(hPipe, &opcode, sizeof(opcode), &written, nullptr) ||
            !WriteFile(hPipe, &length, sizeof(length), &written, nullptr) ||
            !WriteFile(hPipe, payload.c_str(), length, &written, nullptr)) {
            CloseHandle(hPipe);
            continue;
        }

        uint32_t respOp = 0;
        uint32_t respLen = 0;
        DWORD readBytes = 0;
        if (ReadFile(hPipe, &respOp, sizeof(respOp), &readBytes, nullptr) && readBytes == sizeof(respOp) &&
            ReadFile(hPipe, &respLen, sizeof(respLen), &readBytes, nullptr) && readBytes == sizeof(respLen) &&
            respLen > 0 && respLen < 2 * 1024 * 1024) {

            std::string resp(respLen, '\0');
            DWORD total = 0;
            while (total < respLen) {
                DWORD chunk = 0;
                if (!ReadFile(hPipe, &resp[total], respLen - total, &chunk, nullptr) || chunk == 0) {
                    break;
                }
                total += chunk;
            }
            CloseHandle(hPipe);

            if (total == respLen) {
                size_t userPos = resp.find("\"user\":");
                if (userPos != std::string::npos) {
                    std::string userJson = resp.substr(userPos);
                    out.username = ExtractJsonString(userJson, "username");
                    out.global_name = ExtractJsonString(userJson, "global_name");
                    out.user_id = ExtractJsonString(userJson, "id");
                    out.avatar_hash = ExtractJsonString(userJson, "avatar");
                    out.discriminator = ExtractJsonString(userJson, "discriminator");

                    if (!out.username.empty()) {
                        out.is_discord = true;
                        if (out.global_name.empty()) out.global_name = out.username;
                        return true;
                    }
                }
            }
        } else {
            CloseHandle(hPipe);
        }
    }
    return false;
}

bool DiscordManager::TrySentry(DiscordProfile& out, std::vector<DiscordProfile>* outAll) {
    char appdata[MAX_PATH] = {};
    if (!GetEnvironmentVariableA("APPDATA", appdata, MAX_PATH)) return false;

    const char* variants[] = {
        "discord",
        "discordcanary",
        "discordptb",
        "discorddevelopment"
    };

    bool foundAny = false;
    for (const char* variant : variants) {
        std::string sentryPath = std::string(appdata) + "\\" + variant + "\\sentry\\scope_v3.json";
        HANDLE hFile = CreateFileA(sentryPath.c_str(), GENERIC_READ,
                                   FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                   nullptr, OPEN_EXISTING, 0, nullptr);
        if (hFile != INVALID_HANDLE_VALUE) {
            DWORD size = GetFileSize(hFile, nullptr);
            if (size > 0 && size < 5 * 1024 * 1024) {
                std::string buf(size, '\0');
                DWORD read = 0;
                if (ReadFile(hFile, &buf[0], size, &read, nullptr) && read > 0) {
                    CloseHandle(hFile);
                    size_t userPos = buf.find("\"user\":");
                    if (userPos != std::string::npos) {
                        std::string userJson = buf.substr(userPos, 600);
                        DiscordProfile cand;
                        cand.username = ExtractJsonString(userJson, "username");
                        cand.global_name = ExtractJsonString(userJson, "global_name");
                        cand.user_id = ExtractJsonString(userJson, "id");
                        cand.avatar_hash = ExtractJsonString(userJson, "avatar");
                        if (IsValidDiscordUsername(cand.username)) {
                            if (cand.global_name.empty()) cand.global_name = cand.username;
                            cand.is_discord = true;
                            if (!foundAny) {
                                out = cand;
                                foundAny = true;
                            }
                            if (outAll) {
                                outAll->push_back(cand);
                            } else {
                                return true;
                            }
                        }
                    }
                } else {
                    CloseHandle(hFile);
                }
            } else {
                CloseHandle(hFile);
            }
        }
    }
    return foundAny;
}

bool DiscordManager::TryLevelDB(DiscordProfile& out, std::vector<DiscordProfile>* outAll) {
    char appdata[MAX_PATH] = {};
    char localAppdata[MAX_PATH] = {};
    GetEnvironmentVariableA("APPDATA", appdata, MAX_PATH);
    GetEnvironmentVariableA("LOCALAPPDATA", localAppdata, MAX_PATH);

    std::vector<std::string> pathsToScan;
    if (appdata[0]) {
        pathsToScan.push_back(std::string(appdata) + "\\discord\\Local Storage\\leveldb");
        pathsToScan.push_back(std::string(appdata) + "\\discordcanary\\Local Storage\\leveldb");
        pathsToScan.push_back(std::string(appdata) + "\\discordptb\\Local Storage\\leveldb");
        pathsToScan.push_back(std::string(appdata) + "\\discorddevelopment\\Local Storage\\leveldb");
        pathsToScan.push_back(std::string(appdata) + "\\Opera Software\\Opera GX Stable\\Local Storage\\leveldb");
        pathsToScan.push_back(std::string(appdata) + "\\Opera Software\\Opera Stable\\Local Storage\\leveldb");
    }
    if (localAppdata[0]) {
        pathsToScan.push_back(std::string(localAppdata) + "\\Google\\Chrome\\User Data\\Default\\Local Storage\\leveldb");
        pathsToScan.push_back(std::string(localAppdata) + "\\Microsoft\\Edge\\User Data\\Default\\Local Storage\\leveldb");
        pathsToScan.push_back(std::string(localAppdata) + "\\BraveSoftware\\Brave-Browser\\User Data\\Default\\Local Storage\\leveldb");
        pathsToScan.push_back(std::string(localAppdata) + "\\Vivaldi\\User Data\\Default\\Local Storage\\leveldb");
    }

    bool foundAny = false;
    auto pushCand = [&](const DiscordProfile& cand) {
        if (!foundAny || (out.user_id.empty() && !cand.user_id.empty())) {
            out = cand;
        }
        foundAny = true;
        if (outAll) {
            outAll->push_back(cand);
        }
    };

    for (const auto& dirPath : pathsToScan) {
        std::vector<std::string> searchPatterns = { dirPath + "\\*.ldb", dirPath + "\\*.log" };
        for (const auto& pattern : searchPatterns) {
            WIN32_FIND_DATAA fd;
            HANDLE hFind = FindFirstFileA(pattern.c_str(), &fd);
            if (hFind != INVALID_HANDLE_VALUE) {
                do {
                    std::string filePath = dirPath + "\\" + fd.cFileName;
                    HANDLE hFile = CreateFileA(filePath.c_str(), GENERIC_READ,
                                               FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                               nullptr, OPEN_EXISTING, 0, nullptr);
                    if (hFile != INVALID_HANDLE_VALUE) {
                        DWORD fileSize = GetFileSize(hFile, nullptr);
                        if (fileSize > 0 && fileSize < 50 * 1024 * 1024) {
                            std::string buffer(fileSize, '\0');
                            DWORD bytesRead = 0;
                            if (ReadFile(hFile, &buffer[0], fileSize, &bytesRead, nullptr) && bytesRead > 0) {

                                size_t usersBlock = buffer.find("\"users\":[{\"id\":\"");
                                if (usersBlock != std::string::npos) {
                                    std::string slice = buffer.substr(usersBlock, 2000);
                                    DiscordProfile cand;
                                    cand.user_id = ExtractJsonString(slice, "id");
                                    cand.avatar_hash = ExtractJsonString(slice, "avatar");
                                    cand.username = ExtractJsonString(slice, "username");
                                    cand.global_name = ExtractJsonString(slice, "global_name");
                                    cand.discriminator = ExtractJsonString(slice, "discriminator");
                                    if (IsValidDiscordUsername(cand.username)) {
                                        if (cand.global_name.empty()) cand.global_name = cand.username;
                                        cand.is_discord = true;
                                        pushCand(cand);
                                        if (!outAll) {
                                            CloseHandle(hFile);
                                            FindClose(hFind);
                                            return true;
                                        }
                                    }
                                }

                                size_t pos = 0;
                                while ((pos = buffer.find("\"username\":\"", pos)) != std::string::npos) {
                                    pos += 12;
                                    size_t endPos = buffer.find('"', pos);
                                    if (endPos != std::string::npos && endPos > pos) {
                                        size_t len = endPos - pos;
                                        if (len >= 2 && len <= 32) {
                                            std::string found = buffer.substr(pos, len);
                                            if (IsValidDiscordUsername(found)) {
                                                DiscordProfile cand;
                                                cand.username = found;
                                                cand.global_name = found;
                                                cand.is_discord = true;

                                                size_t windowStart = (pos > 300) ? pos - 300 : 0;
                                                std::string window = buffer.substr(windowStart, 600);
                                                cand.user_id = ExtractJsonString(window, "id");
                                                cand.avatar_hash = ExtractJsonString(window, "avatar");
                                                std::string gn = ExtractJsonString(window, "global_name");
                                                if (!gn.empty()) cand.global_name = gn;

                                                pushCand(cand);
                                                if (!outAll) {
                                                    CloseHandle(hFile);
                                                    FindClose(hFind);
                                                    return true;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        CloseHandle(hFile);
                    }
                } while (FindNextFileA(hFind, &fd));
                FindClose(hFind);
            }
        }
    }
    return foundAny;
}

void DiscordManager::FallbackWindowsUser(DiscordProfile& out) {
    char winUser[256] = {};
    DWORD sz = sizeof(winUser);
    if (GetUserNameA(winUser, &sz) && winUser[0]) {
        out.username = winUser;
    } else {
        out.username = "User";
    }
    out.global_name = out.username;
    out.discriminator = "";
    out.is_discord = false;
}

bool DiscordManager::DownloadAvatarBytes(const std::string& userId, const std::string& avatarHash, std::vector<uint8_t>& outBytes) {
    if (userId.empty() || avatarHash.empty()) return false;
    std::string url = "https://cdn.discordapp.com/avatars/" + userId + "/" + avatarHash + ".png?size=64";

    HINTERNET hNet = InternetOpenA("Mozilla/5.0 (Windows NT 10.0; Win64; x64)", INTERNET_OPEN_TYPE_PRECONFIG, nullptr, nullptr, 0);
    if (!hNet) return false;

    DWORD flags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_SECURE;
    HINTERNET hUrl = InternetOpenUrlA(hNet, url.c_str(), nullptr, 0, flags, 0);
    if (!hUrl) {
        InternetCloseHandle(hNet);
        return false;
    }

    char buf[4096];
    DWORD read = 0;
    while (InternetReadFile(hUrl, buf, sizeof(buf), &read) && read > 0) {
        outBytes.insert(outBytes.end(), reinterpret_cast<uint8_t*>(buf), reinterpret_cast<uint8_t*>(buf) + read);
    }

    InternetCloseHandle(hUrl);
    InternetCloseHandle(hNet);
    return !outBytes.empty();
}
