#pragma once
#include <string>

class SupabaseAuth {
public:
    static SupabaseAuth& Get() {
        static SupabaseAuth instance;
        return instance;
    }

    void WarmupAsync() {}
    bool IsChecking() const { return false; }
    bool IsAuthenticated() const { return authenticated_; }
    std::string GetStatusMessage() const { return status_; }

    void VerifyAsync(const char* key) {
        if (key && key[0] != '\0') {
            authenticated_ = true;
            status_ = "OK";
        } else {
            authenticated_ = false;
            status_ = "Invalid ID";
        }
    }

private:
    bool authenticated_ = false;
    std::string status_;
};
