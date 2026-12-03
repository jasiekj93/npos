#pragma once

/**
 * @file UartInterrupt.hpp
 * @author Adrian Szczepanski
 * @date 02-10-2026
 */

#include <iostream>

#include <libnpos/driver/hal/Uart.hpp>

namespace npos::driver::emulator
{
    class UartInterrupt : public npos::driver::hal::UartInterrupt
    {
    public:
        explicit UartInterrupt(bool verbose = false) : verbose(verbose) {}

        bool init() override
        {
            initialized = true;
            return true;
        }

        void deinit() override
        {
        }

        bool transmitIt(const uint8_t* data, size_t size) override 
        {
            if(not initialized)
                return false;

            if(verbose)

                std::cout << "Emulator: UartInterrupt transmitIt, size: " << size << std::endl;

            if(interruptHandler)
                interruptHandler->handleInterrupt({npos::driver::hal::Interrupt::Type::UART, Event::TRANSMIT_COMPLETE});
            return true;
        }

        bool receiveIt(uint8_t* data, size_t size) override
        {
            if(not initialized)
                return false;

            if(verbose)

                std::cout << "Emulator: UartInterrupt receiveIt, size: " << size << std::endl;

            if(interruptHandler)
                interruptHandler->handleInterrupt({npos::driver::hal::Interrupt::Type::UART, Event::RECEIVE_COMPLETE});
            return true;
        }

        void enableInterrupts() override
        {
            // std::cout << "Emulator: Hash enableInterrupts" << std::endl;
        }

        void disableInterrupts() override
        {
            // std::cout << "Emulator: Hash disableInterrupts" << std::endl;
        }

        void setHandler(npos::driver::hal::InterruptHandler* handler) override
        {
            interruptHandler = handler;
        }

        bool initialized = false;
        npos::driver::hal::InterruptHandler* interruptHandler = nullptr;
        bool verbose;
    };
}
