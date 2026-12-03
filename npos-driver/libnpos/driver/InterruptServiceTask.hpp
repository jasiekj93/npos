#pragma once

/**
 * @file InterruptServiceTask.hpp
 * @author Adrian Szczepanski
 * @date 01-10-2026
 */

#include <libnpos/kernel/ipc/ServiceTask.hpp>
#include <libnpos/driver/InterruptService.hpp>

namespace npos::driver
{
    // Subscribed services are InterruptServices, the list holds them as Services and they are cast back on use.
    class InterruptServiceTask : public kernel::ipc::ServiceTask
    {
    public:
        using InterruptServiceListInt = ServiceListInt;

        template<size_t N>
        using InterruptServiceList = ServiceList<N>;

        InterruptServiceTask(Priority priority, InterruptServiceListInt& services, RequestQueueInt& requestQueue,
            ResponseQueueInt& responseQueue, kernel::ipc::Bus& bus);

        // Hides ServiceTask::subscribe, so a service that is not an InterruptService cannot be subscribed by mistake.
        bool subscribe(InterruptService& service);

        bool isReady() const override;
        void process() override;
    };

    template <size_t REQUEST_SIZE, size_t RESPONSE_SIZE, size_t SERVICES>
    class InterruptServiceTaskStatic : public InterruptServiceTask
    {
    public:
        InterruptServiceTaskStatic(Priority priority, kernel::ipc::Bus& bus)
            : InterruptServiceTask(priority, servicesStatic, requestQueueStatic, responseQueueStatic, bus)
        {
        }

    private:
        InterruptServiceList<SERVICES> servicesStatic;
        RequestQueue<REQUEST_SIZE> requestQueueStatic;
        ResponseQueue<RESPONSE_SIZE> responseQueueStatic;
    };
}
