#pragma once
#include "models/time.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace models {

constexpr std::size_t kMaxText = 500;

struct Message {
    uint32_t id = 0;
    std::string from;
    std::string to;
    std::string text;
    Timestamp createdAt = 0;
    Timestamp deliverAt = 0;

    bool delayed() const {
        return deliverAt > createdAt;
    }

    bool reminder() const {
        return from == to;
    }

    bool operator==(const Message &) const = default;
};

bool validText(std::string_view text);

enum class Delivery { Online, Stored };

struct DeliveryReport {
    Message message;
    Delivery delivery = Delivery::Online;
};

}
