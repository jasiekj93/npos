#pragma once

/**
 * @file FakeBus.hpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <etl/vector.h>

#include <libnpos/kernel/ipc/Bus.hpp>

namespace mock
{
    class FakeBus : public npos::kernel::ipc::Bus
    {
    public:
        void send(npos::kernel::ipc::Message& message) override { sent.push_back(&message); }
        void respond(npos::kernel::ipc::Message& message) override { responded.push_back(&message); }
        void release(npos::kernel::ipc::Message* message) override { released.push_back(message); }

        etl::vector<npos::kernel::ipc::Message*, 16> sent;
        etl::vector<npos::kernel::ipc::Message*, 16> responded;
        etl::vector<npos::kernel::ipc::Message*, 16> released;
    };
}
