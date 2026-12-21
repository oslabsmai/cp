#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace pkg::shm {

constexpr uint32_t kMagic = 0x474D5344;
constexpr uint32_t kVersion = 2;
constexpr std::size_t kSlots = 32;
constexpr uint32_t kRingSize = 64;
constexpr std::size_t kNameSize = 32;
constexpr std::size_t kTextSize = 1024;

struct Packet {
    uint32_t type;
    uint32_t requestId;
    uint32_t id;
    uint32_t flags;
    int64_t createdAt;
    int64_t deliverAt;
    char from[kNameSize];
    char to[kNameSize];
    char text[kTextSize];
};

struct Ring {
    std::atomic<uint32_t> head;
    std::atomic<uint32_t> tail;
    Packet items[kRingSize];
};

enum SlotState : uint32_t { kFree = 0, kOnline = 1 };

struct Slot {
    std::atomic<int32_t> pid;
    std::atomic<uint32_t> state;
    Ring up;
    Ring down;
};

struct Region {
    uint32_t magic;
    uint32_t version;
    std::atomic<uint64_t> epoch;
    std::atomic<int32_t> serverPid;
    Slot slots[kSlots];
};

static_assert(std::is_trivially_copyable_v<Packet>);
static_assert(std::atomic<uint32_t>::is_always_lock_free);
static_assert(std::atomic<int32_t>::is_always_lock_free);
static_assert(std::atomic<uint64_t>::is_always_lock_free);
static_assert((kRingSize & (kRingSize - 1)) == 0, "ring size must be 2^n");

}
