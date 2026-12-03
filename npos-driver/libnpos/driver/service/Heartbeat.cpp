/**
 * @file Heartbeat.cpp
 * @author Adrian Szczepanski
 * @date 19-10-2026
 */

#include "Heartbeat.hpp"

using namespace npos;
using namespace npos::driver::service;

Heartbeat::Heartbeat(Api& api, etl::string_view ledName, sys::dev::msg::Led::Id ledId, sys::dev::Tick interval)
    : kernel::ipc::Service(api)
    , ledName(ledName)
    , ledId(ledId)
    , interval(interval)
{
}

void Heartbeat::initialize()
{
    sys::dev::api::open(*this, ledName);
}

void Heartbeat::handleRequest(kernel::ipc::Message&)
{
}

void Heartbeat::handleResponse(kernel::ipc::Message& message)
{
    if(message.type == sys::dev::msg::Type::OPEN)
        onOpen(static_cast<sys::dev::msg::Open&>(message));
    else if(message.type == sys::dev::msg::Type::TIMER)
        onTimer(static_cast<sys::dev::msg::Timer&>(message));
}

bool Heartbeat::acceptsRequest(kernel::ipc::Message::Type) const
{
    return false;
}

void Heartbeat::onOpen(sys::dev::msg::Open& response)
{
    if(started or response.getStatus() != sys::dev::msg::Open::Status::SUCCESS)
        return;

    led = response.getOpened();
    started = true;
    sys::dev::api::timerRegister(*this, sys::dev::msg::Timer::Mode::REPEATING, interval);
}

void Heartbeat::onTimer(sys::dev::msg::Timer& response)
{
    if(started and response.getStatus() == sys::dev::msg::Timer::Status::SUCCESS)
        sys::dev::api::ledToggle(*this, led, ledId);
}
