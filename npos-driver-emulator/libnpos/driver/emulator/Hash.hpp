#pragma once

/**
 * @file Hash.hpp
 * @author Adrian Szczepanski
 * @date 01-10-2026
 */

#include <iostream>

#include <libnpos/driver/hal/Hash.hpp>

namespace npos::driver::emulator
{
    class Hash : public npos::driver::hal::Hash
    {
    public:
        explicit Hash(bool verbose = false) : verbose(verbose) {}

        bool init() override
        {
            initialized = true;
            return true;
        }

        void deinit() override
        {
        }

        bool startIt(etl::span<const uint8_t> input, etl::span<uint8_t> output) override
        {
            if(not initialized)
                return false;

            if(output.size() < DIGEST_SIZE)
                return false;

            if(verbose)
                std::cout << "Emulator: Hash startIt, input size: " << input.size() << ", output size: " << output.size() << std::endl;

            etl::fill(output.begin(), output.end(), 0);
            
            if(interruptHandler)
                interruptHandler->handleInterrupt({npos::driver::hal::Interrupt::Type::HASH_INT, Event::DIGEST_COMPLETE});
            return true;
        }

        bool accumulateIt(etl::span<const uint8_t> input, bool& finished) override 
        {
            if(not initialized)
                return false;

            if(verbose)
                std::cout << "Emulator: Hash accumulateIt, size: " << input.size() << std::endl;

            finished = false;

            if(interruptHandler)
                interruptHandler->handleInterrupt({npos::driver::hal::Interrupt::Type::HASH_INT, Event::INPUT_COMPLETE});
            return true;
        }

        bool accumulateEndIt(etl::span<const uint8_t> input, etl::span<uint8_t> output) override
        {
            if(not initialized)
                return false;

            if(output.size() < DIGEST_SIZE)
                return false;

            if(verbose)
                std::cout << "Emulator: Hash accumulateEndIt, input size: " << input.size() << ", output size: " << output.size() << std::endl;

            etl::fill(output.begin(), output.end(), 0);
            
            if(interruptHandler)
                interruptHandler->handleInterrupt({npos::driver::hal::Interrupt::Type::HASH_INT, Event::DIGEST_COMPLETE});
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
