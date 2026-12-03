/**
 * @file InterruptServiceTask.cpp
 * @author Adrian Szczepanski
 * @date 01-10-2026
 */

#include "InterruptServiceTask.hpp"

using namespace npos::driver;

InterruptServiceTask::InterruptServiceTask(Priority priority, InterruptServiceListInt& services, RequestQueueInt& requestQueue,
    ResponseQueueInt& responseQueue, kernel::ipc::Bus& bus)
    : kernel::ipc::ServiceTask(priority, services, requestQueue, responseQueue, bus)
{
}

bool InterruptServiceTask::subscribe(InterruptService& service)
{
    return ServiceTask::subscribe(service);
}

bool InterruptServiceTask::isReady() const
{
    for(auto& service : getServices())
    {
        auto& interruptService = static_cast<InterruptService&>(*service);

        if(interruptService.isInterruptPending())
            return true;
    }

    return ServiceTask::isReady();
}

void InterruptServiceTask::process()
{
    for(auto& service : getServices())
    {
        auto& interruptService = static_cast<InterruptService&>(*service);

        if(interruptService.isInterruptPending())
            return interruptService.processInterrupt();
    }

    return ServiceTask::process();
}
