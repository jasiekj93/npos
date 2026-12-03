#pragma once

/**
 * @file FakeSystemTick.hpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <libnpos/driver/hal/SystemTick.hpp>

namespace mock
{
    class FakeSystemTick : public npos::driver::hal::SystemTick
    {
    public:
        npos::sys::dev::Tick getTick() const override { return tick; }

        npos::sys::dev::Tick tick = 0;
    };
}
