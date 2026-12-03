/**
 * @file LedHandler.cpp
 * @author Adrian Szczepanski
 * @date 01-10-2026
 */

#include "LedHandler.hpp"

using namespace npos;
using namespace npos::driver::service;

LedHandler::LedHandler(Api& api, Leds& leds, etl::string_view name)
    : kernel::ipc::Service(api)
    , leds(leds)
    , name(name)
    , owner(kernel::ipc::NULL_OID)
{
}

void LedHandler::handleRequest(kernel::ipc::Message& message)
{
    if(message.type == sys::dev::msg::Type::LED)
    {
        auto& request = static_cast<sys::dev::msg::Led&>(message);

        if(request.getId() >= leds.size())
            return getApi().respond(request.setStatus(sys::dev::msg::Led::Status::LED_NOT_FOUND));

        if(request.getOperation() == sys::dev::msg::Led::Operation::ON)
            leds[request.getId()]->on();
        else if(request.getOperation() == sys::dev::msg::Led::Operation::OFF)
            leds[request.getId()]->off();
        else if(request.getOperation() == sys::dev::msg::Led::Operation::TOGGLE)
            leds[request.getId()]->toggle();
        else
            return handleUnknownRequest(message);

        return getApi().respond(request.setStatus(sys::dev::msg::Led::Status::SUCCESS));
    }
    else if(message.type == sys::dev::msg::Type::OPEN)
        return open(message);
    else if(message.type == sys::dev::msg::Type::CLOSE)
        return close(message);
}

void LedHandler::handleResponse(kernel::ipc::Message&)
{
}

bool LedHandler::acceptsRequest(kernel::ipc::Message::Type type) const
{
    return (type == sys::dev::msg::Type::LED or
            type == sys::dev::msg::Type::OPEN or
            type == sys::dev::msg::Type::CLOSE);
}

void LedHandler::open(kernel::ipc::Message& message)
{
    auto& request = static_cast<sys::dev::msg::Open&>(message);

    if(request.getName() != name)
        return;

    if(owner == request.sender)
        return api.respond(request.setStatus(sys::dev::msg::Open::Status::ALREADY_OPENED));

    if(owner != kernel::ipc::NULL_OID)
        return api.respond(request.setStatus(sys::dev::msg::Open::Status::LOCKED));

    owner = request.sender;
    auto status = sys::dev::msg::Open::Status::SUCCESS;
    api.respond(request.setStatus(status).setOpened(getOid()));
}

void LedHandler::close(kernel::ipc::Message& message)
{
    auto& request = static_cast<sys::dev::msg::Close&>(message);

    if(owner == kernel::ipc::NULL_OID)
        return api.respond(request.setStatus(sys::dev::msg::Close::Status::NOT_INITIALIZED));

    if(owner != message.sender)
        return api.respond(request.setStatus(sys::dev::msg::Close::Status::LOCKED));

    owner = kernel::ipc::NULL_OID;
    api.respond(request.setStatus(sys::dev::msg::Close::Status::SUCCESS));
}
