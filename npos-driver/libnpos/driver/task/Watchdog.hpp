#pragma once

/**
 * @file Watchdog.hpp
 * @author Adrian Szczepanski
 * @date 02-10-2026
 */

#include <libnpos/kernel/nps/Task.hpp>
#include <libnpos/driver/hal/Watchdog.hpp>

namespace npos::driver::task
{
    class Watchdog: public kernel::nps::Task
    {
    public:
        static constexpr Priority PRIORITY = 0;

        explicit Watchdog(hal::Watchdog& watchdog)
            : kernel::nps::Task(PRIORITY)
            , watchdog(watchdog)
        {
        }

        void initialize() override 
        {
            if(not watchdog.init())
                return; //TODO handle
        }

        inline bool isReady() const override { return true; }

        void process() override
        {
            watchdog.refresh();
        }

    private:
        hal::Watchdog& watchdog;
    };
}
