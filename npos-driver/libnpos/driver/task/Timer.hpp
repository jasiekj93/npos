#pragma once

/**
 * @file Timer.hpp
 * @author Adrian Szczepanski
 * @date 02-10-2026
 */

#include <etl/functional.h>
#include <etl/priority_queue.h>
#include <etl/vector.h>

#include <libnpos/sys/dev/msg/Timer.hpp>
#include <libnpos/kernel/nps/Task.hpp>
#include <libnpos/kernel/ipc/Bus.hpp>
#include <libnpos/kernel/ipc/Port.hpp>
#include <libnpos/driver/hal/SystemTick.hpp>

namespace npos::driver::task
{
    struct CompareTimerMessage : public etl::binary_function<sys::dev::msg::Timer*, sys::dev::msg::Timer*, bool>
    {
        // etl::priority_queue keeps the "largest" element on top, so order by greater to get the earliest event first.
        bool operator()(const sys::dev::msg::Timer* lhs, const sys::dev::msg::Timer* rhs) const
        {
            auto difference = static_cast<int32_t>(lhs->getEventTick() - rhs->getEventTick());
            return difference > 0;
        }
    };

    class Timer : public kernel::nps::Task, public kernel::ipc::Port
    {
    public:
        using MessageQueueInt = etl::ipriority_queue<sys::dev::msg::Timer*, etl::ivector<sys::dev::msg::Timer*>, CompareTimerMessage>;

        template <size_t N>
        using MessageQueue = etl::priority_queue<sys::dev::msg::Timer*, N, etl::vector<sys::dev::msg::Timer*, N>, CompareTimerMessage>;

        Timer(Priority priority, MessageQueueInt& messageQueue, kernel::ipc::Bus& bus, hal::SystemTick& systemTick);

        //Port
        bool accepts(kernel::ipc::Message::Type type) const override;
        void receiveRequest(const kernel::ipc::Message& message) override;
        // The timer sends no requests, so there is nothing to answer.
        void receiveResponse(const kernel::ipc::Message& message) override;
        void handleUnknownRequest(kernel::ipc::Message& message) override;

        //nps::Task
        bool isReady() const override;
        void process() override;

    private:
        MessageQueueInt& messageQueue;
        hal::SystemTick& systemTick;
        kernel::ipc::Bus& bus;
    };

    template<size_t SIZE>
    class TimerStatic : public Timer
    {
    public:
        TimerStatic(Priority priority, hal::SystemTick& systemTick, kernel::ipc::Bus& bus)
            : Timer(priority, messageQueueStatic, bus, systemTick)
        {
        }

    private:
        MessageQueue<SIZE> messageQueueStatic;
    };
}
