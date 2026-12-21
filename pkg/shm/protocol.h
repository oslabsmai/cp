#pragma once
#include "pkg/shm/layout.h"

#include <cstring>
#include <string>
#include <string_view>

namespace pkg::shm {

enum class PacketType : uint32_t {
    Login = 1,
    Logout = 2,
    Ping = 3,
    Send = 4,
    Schedule = 5,
    Scheduled = 6,
    Cancel = 7,
    Online = 8,
    Ok = 101,
    Error = 102,
    Pong = 103,
    Item = 104,
    ListEnd = 105,
    Incoming = 201,
    Delivered = 202,
    Shutdown = 203,
};

enum class ErrorCode : uint32_t { InvalidInput = 1, NotFound, Conflict, Forbidden, Internal };

enum class ErrorField : uint32_t { None = 0, Login, Recipient, Text, Time };

constexpr uint32_t kStoredFlag = 1;

inline Packet makePacket(PacketType type, uint32_t requestId = 0) {
    Packet packet;
    std::memset(&packet, 0, sizeof packet);
    packet.type = static_cast<uint32_t>(type);
    packet.requestId = requestId;

    return packet;
}

inline PacketType typeOf(const Packet &packet) {
    return static_cast<PacketType>(packet.type);
}

template <std::size_t N> void setField(char (&field)[N], std::string_view value) {
    std::size_t size = value.size() < N - 1 ? value.size() : N - 1;
    std::memcpy(field, value.data(), size);
    field[size] = '\0';
}

template <std::size_t N> std::string field(const char (&field)[N]) {
    std::size_t size = 0;

    while (size < N && field[size] != '\0') {
        ++size;
    }

    return std::string(field, size);
}

}
