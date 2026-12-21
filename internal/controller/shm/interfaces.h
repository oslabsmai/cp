#pragma once
#include "models/message.h"
#include "models/user.h"

#include <cstdint>
#include <string>
#include <vector>

namespace controller::shm {

class ChatService {
public:
    virtual ~ChatService();

    virtual std::size_t login(models::SessionId session, const std::string &name) = 0;

    virtual void logout(models::SessionId session) = 0;

    virtual std::vector<std::string> online() const = 0;

    virtual models::Delivery send(models::SessionId session,
                                  const std::string &to,
                                  const std::string &text) = 0;

    virtual models::Message schedule(models::SessionId session,
                                     const std::string &to,
                                     const std::string &text,
                                     models::Timestamp at) = 0;

    virtual std::vector<models::Message> scheduled(models::SessionId session) const = 0;

    virtual void cancel(models::SessionId session, uint32_t id) = 0;
};

class Logger {
public:
    virtual ~Logger();

    virtual void info(const std::string &line) = 0;
};

}
