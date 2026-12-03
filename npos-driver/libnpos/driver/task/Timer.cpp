/**
 * @file Timer.cpp
 * @author Adrian Szczepanski
 * @date 02-10-2026
 */

#include "Timer.hpp"

using namespace npos;
using namespace npos::driver::task;

Timer::Timer(Priority priority, MessageQueueInt& messageQueue, kernel::ipc::Bus& bus, hal::SystemTick& systemTick)
    : kernel::nps::Task(priority)
    , messageQueue(messageQueue)
    , systemTick(systemTick)
    , bus(bus)
{
}

bool Timer::accepts(kernel::ipc::Message::Type type) const
{
    return type == sys::dev::msg::Type::TIMER;
}

void Timer::receiveRequest(const kernel::ipc::Message& message)
{
    if(message.type != sys::dev::msg::Type::TIMER)
    {
        auto& unknown = const_cast<kernel::ipc::Message&>(message);
        handleUnknownRequest(unknown);
        return bus.release(&unknown);
    }

    auto& timerMessage = const_cast<sys::dev::msg::Timer&>(static_cast<const sys::dev::msg::Timer&>(message));
    if(messageQueue.full())
    {
        bus.respond(timerMessage.setStatus(sys::dev::msg::Timer::Status::NO_MEMORY));
        bus.release(&timerMessage);
    }
    else
    {
        timerMessage.setEventTick(systemTick.getTick() + timerMessage.getInterval());
        timerMessage.recipient = timerMessage.getTarget();
        messageQueue.push(&timerMessage);
    }
}

void Timer::receiveResponse(const kernel::ipc::Message& message)
{
    bus.release(const_cast<kernel::ipc::Message*>(&message));
}

void Timer::handleUnknownRequest(kernel::ipc::Message& message)
{
    message.output.status = kernel::ipc::Message::STATUS_MESSAGE_NOT_SUPPORTED;
    bus.respond(message);
}

bool Timer::isReady() const
{
    if(messageQueue.empty())
        return false;
    else
        return (static_cast<int32_t>(systemTick.getTick() - messageQueue.top()->getEventTick()) >= 0);
}

void Timer::process()
{
    if(messageQueue.empty())
        return;

    // top() refers to a slot inside the heap, which pop() overwrites, so keep a copy of the pointer.
    sys::dev::msg::Timer* timerMessage = messageQueue.top();

    if(timerMessage->getEventTick() > systemTick.getTick())
        return;

    messageQueue.pop();
    bus.respond(timerMessage->setStatus(sys::dev::msg::Timer::Status::SUCCESS));

    if(timerMessage->getMode() == sys::dev::msg::Timer::Mode::REPEATING)
    {
        timerMessage->setEventTick(systemTick.getTick() + timerMessage->getInterval());
        messageQueue.push(timerMessage);
    }
    else
        bus.release(timerMessage);
}
