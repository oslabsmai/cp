#pragma once
#include "adapters/client/errors.h"
#include "service/errors.h"

#include <string>

namespace service::messenger {

template <typename Call> auto remote(const std::string &operation, Call call) {
    namespace client = adapters::client;

    try {
        return call();
    } catch (const client::InvalidInputError &error) {
        Field field = Field::Text;

        switch (error.field()) {
            case client::Field::Login:
                field = Field::Login;
                break;
            case client::Field::Recipient:
                field = Field::Recipient;
                break;
            case client::Field::Time:
                field = Field::Time;
                break;
            default:
                break;
        }

        throw InvalidInputError(field, operation + ": " + error.what());
    } catch (const client::NotFoundError &error) {
        throw NotFoundError(operation + ": " + error.what());
    } catch (const client::ConflictError &error) {
        throw ConflictError(operation + ": " + error.what());
    } catch (const client::ForbiddenError &error) {
        throw ForbiddenError(operation + ": " + error.what());
    } catch (const client::UnavailableError &error) {
        throw UnavailableError(operation + ": " + error.what());
    } catch (const client::Error &error) {
        throw InternalError(operation + ": " + error.what());
    }
}

}
