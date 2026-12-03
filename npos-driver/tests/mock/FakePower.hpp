#pragma once

/**
 * @file FakePower.hpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <libnpos/driver/hal/Power.hpp>

namespace mock
{
    class FakePower : public npos::driver::hal::Power
    {
    public:
        void enterSleepMode() override { sleepCount++; }

        int sleepCount = 0;
    };
}
