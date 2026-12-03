/**
 * @file InterruptService.cpp
 * @author Adrian Szczepanski
 * @date 01-10-2026
 */

#include "InterruptService.hpp"

using namespace npos::driver;

InterruptService::InterruptService(Api& api, InterruptQueueInt& interruptQueue, hal::Interruptable& device)
    : kernel::ipc::Service(api)
    , interruptQueue(interruptQueue)
    , device(device)
{
    device.setHandler(this);
}

void InterruptService::handleInterrupt(const hal::Interrupt& interrupt)
{
    if(interruptQueue.full())
        return; //TODO handle

    interruptQueue.push(interrupt);
}

bool InterruptService::isInterruptPending() const
{
    bool ready = false;

    device.disableInterrupts();
    ready = (not interruptQueue.empty());
    device.enableInterrupts();

    return ready;
}

void InterruptService::processInterrupt()
{
    device.disableInterrupts();
    if(interruptQueue.empty())
    {
        device.enableInterrupts();
        return;
    }

    hal::Interrupt interrupt = interruptQueue.front();
    interruptQueue.pop();
    device.enableInterrupts();

    onInterrupt(interrupt);
}
