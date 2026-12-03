#pragma once

/**
 * @file Interrupt.hpp
 * @author Adrian Szczepanski
 * @date 16-09-2026
 */

#include <cstdint>

namespace npos::driver::hal
{
    struct Interrupt
    {
        enum Type
        {
            HASH_INT = 0,
            UART,
            WATCHDOG
        };

        using Code = uint8_t;
        using Value = uint32_t;

        Type type;
        Code code;
        Value value;
    };

    class InterruptHandler
    {
    public:
        virtual ~InterruptHandler() = default;

        virtual void handleInterrupt(const Interrupt&) = 0;
    };

    class Interruptable
    {
    public:
        virtual ~Interruptable() = default;

        virtual void enableInterrupts() = 0;
        virtual void disableInterrupts() = 0;
        virtual void setHandler(InterruptHandler*) = 0;
    };
}