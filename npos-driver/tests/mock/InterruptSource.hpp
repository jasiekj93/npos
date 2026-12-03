#pragma once

/**
 * @file InterruptSource.hpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <libnpos/driver/hal/Interrupt.hpp>

namespace mock
{
    class InterruptSource
    {
    public:
        void fire(npos::driver::hal::Interrupt::Type type, npos::driver::hal::Interrupt::Code code, npos::driver::hal::Interrupt::Value value = 0)
        {
            if(handler)
                handler->handleInterrupt({ type, code, value });
        }

        npos::driver::hal::InterruptHandler* handler = nullptr;
        int enableCount = 0;
        int disableCount = 0;
    };
}
