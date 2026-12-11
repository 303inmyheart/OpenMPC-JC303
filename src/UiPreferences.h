#pragma once
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

// Device preference, deliberately absent from sound/project chunks. File I/O is
// confined to construction and the worker; setters only publish an atomic token.
class UiPreferences {
public:
    static std::shared_ptr<UiPreferences> shared(const char* directory);
    explicit UiPreferences(std::string directory);
    ~UiPreferences();
    bool banner() const { return token.load(std::memory_order_acquire)&1; }
    void banner(bool visible);
    int status() const; // 0 saved/default, 1 saving, 2 could not save
private:
    bool save(bool visible) const;
    void run();
    std::string directory;
    std::atomic<uint64_t> token{1},saved{1},failed{UINT64_MAX};
    std::atomic<bool> stop{false};
    std::mutex mutex;
    std::condition_variable wake;
    std::thread worker;
};
