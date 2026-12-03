#pragma once

/**
 * @file InterruptService.hpp
 * @author Adrian Szczepanski
 * @date 01-10-2026
 */

#include <etl/queue.h>
#include <etl/utility.h>

#include <libnpos/kernel/ipc/Service.hpp>
#include <libnpos/driver/hal/Interrupt.hpp>

namespace npos::driver
{
    class InterruptService : public kernel::ipc::Service, public hal::InterruptHandler
    {
    public:
        using InterruptQueueInt = etl::iqueue<hal::Interrupt>;

        template<size_t N>
        using InterruptQueue = etl::queue<hal::Interrupt, N>;

        InterruptService(Api& api, InterruptQueueInt& interruptQueue, hal::Interruptable& device);

        virtual void onInterrupt(const hal::Interrupt& interrupt) = 0;

        //from ISR
        void handleInterrupt(const hal::Interrupt& interrupt) override;

        bool isInterruptPending() const;
        void processInterrupt();

    private:
        InterruptQueueInt& interruptQueue;
        hal::Interruptable& device;
    };

    namespace detail
    {
        // Constructed before the service base, so the queue is ready when the service gets it.
        template<size_t QUEUE_SIZE>
        struct InterruptQueueStorage
        {
            InterruptService::InterruptQueue<QUEUE_SIZE> interruptQueueStatic;
        };
    }

    // Owns the interrupt queue of a service whose constructor is (Api&, InterruptQueueInt&, other arguments...).
    template<typename ServiceType, size_t QUEUE_SIZE>
    class InterruptServiceStatic : private detail::InterruptQueueStorage<QUEUE_SIZE>, public ServiceType
    {
    public:
        template<typename... Args>
        explicit InterruptServiceStatic(kernel::ipc::Service::Api& api, Args&&... args)
            : ServiceType(api, this->interruptQueueStatic, etl::forward<Args>(args)...)
        {
        }
    };
}
