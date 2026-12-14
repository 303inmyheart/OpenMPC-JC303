#pragma once
#include "sequencer/PatternData.h"
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

// Shared user library. Realtime callers only copy bounded payloads using a
// nonblocking try-lock; text parsing and disk access belong to the I/O worker.
class PatternLibrary {
public:
    static constexpr int Count=16, MappingCount=3+Count;
    static std::shared_ptr<PatternLibrary> shared(const char* directory);
    explicit PatternLibrary(std::string directory);
    ~PatternLibrary();
    // 0 empty, 1 copied, -1 temporarily busy. Never wait in an audio callback.
    int recall(int slot,PatternData& pattern,uint64_t& version);
    bool store(int slot,const PatternData& pattern,uint64_t* version=nullptr);
    bool present(int slot) const {return slots[slot].valid.load();}
    uint64_t slotVersion(int slot)const{return slots[slot].revision.load();}
    uint64_t revision()const{return generation.load();}
    int status()const; // 0 saved, 1 saving, 2 save/load error
    bool invalid()const{return loadError;}
    int mapping(int role=0)const{return midiMap[role].load();} // 0 knob, 1 next, 2 previous, 3..18 direct slots; +2048 means note
    bool learn(int channel,int cc);
    bool learnButton(int role,int channel,int key,bool note);
    bool forget();
    static bool learnable(int cc);
private:
    struct Slot {
        std::atomic_flag guard=ATOMIC_FLAG_INIT;
        PatternData pattern;
        std::atomic<bool> valid{false};
        std::atomic<uint64_t> revision{0};
    };
    std::array<Slot,Count> slots;
    std::string directory;
    bool loadError=false;
    std::array<std::atomic<int>,MappingCount> midiMap{};
    std::atomic_flag mapGuard=ATOMIC_FLAG_INIT;
    bool assign(int role,int value);
    std::atomic<uint64_t> generation{0},saved{0},failed{UINT64_MAX};
    std::atomic<bool> stop{false};
    std::mutex mutex;
    std::condition_variable wake;
    std::thread worker;
    void run();
    bool writeFile(const std::array<PatternData,Count>& patterns,const std::array<bool,Count>& valid,const std::array<int,MappingCount>& mappings)const;
    void readFile();
};
