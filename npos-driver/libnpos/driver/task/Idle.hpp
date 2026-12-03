#pragma once

/**
 * @file IdleTask.hpp
 * @author Adrian Szczepanski
 * @date 02-10-2026
 */

#include <libnpos/kernel/nps/Task.hpp>
#include <libnpos/driver/hal/Power.hpp>

namespace npos::driver::task
{
    class Idle: public kernel::nps::Task
    {
    public:
        static constexpr Priority PRIORITY = 0;

        explicit Idle(hal::Power& power)
            : kernel::nps::Task(PRIORITY)
            , power(power)
        {
        }

        inline bool isReady() const override { return true; }

        void process() override
        {
            power.enterSleepMode();
        }

    private:
        hal::Power& power;
    };
}
