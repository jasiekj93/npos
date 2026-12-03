#pragma once

/**
 * @file Kernel.hpp
 * @author Adrian Szczepanski
 * @date 03-12-2026
 */

#include <libnpos/kernel/ipc/SystemBus.hpp>
#include <libnpos/kernel/nps/Scheduler.hpp>

namespace npos::kernel
{
    // Container of the bus and the scheduler, which every system needs together.
    class Kernel
    {
    public:
        Kernel(ipc::SystemBus& bus, nps::Scheduler& scheduler)
            : bus(bus)
            , scheduler(scheduler)
        {
        }

        inline ipc::SystemBus& getBus() { return bus; }
        inline nps::Scheduler& getScheduler() { return scheduler; }

    private:
        ipc::SystemBus& bus;
        nps::Scheduler& scheduler;
    };

    template<size_t PORTS, size_t POOL_SIZE, size_t MAX_TASKS>
    class KernelStatic : public Kernel
    {
    public:
        explicit KernelStatic(ipc::PortId initialPort)
            : Kernel(busStatic, schedulerStatic)
            , busStatic(initialPort)
        {
        }

    private:
        ipc::SystemBusStatic<PORTS, POOL_SIZE> busStatic;
        nps::SchedulerStatic<MAX_TASKS> schedulerStatic;
    };
}
