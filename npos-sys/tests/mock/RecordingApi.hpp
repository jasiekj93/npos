#pragma once

/**
 * @file RecordingApi.hpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <etl/vector.h>

#include <libnpos/kernel/ipc/Service.hpp>

namespace mock
{
    // Service::Api that only remembers what was sent and responded.
    class RecordingApi : public npos::kernel::ipc::Service::Api
    {
    public:
        void send(npos::kernel::ipc::Service& sender, npos::kernel::ipc::Message& message) override
        {
            message.sender = sender.getOid();
            sent.push_back(message);
        }
        void respond(npos::kernel::ipc::Message& message) override
        {
            responded.push_back(message);
        }
        npos::kernel::ipc::PortId getPortId() const override { return portId; }

        npos::kernel::ipc::PortId portId = 3;
        etl::vector<npos::kernel::ipc::Message, 16> sent;
        etl::vector<npos::kernel::ipc::Message, 16> responded;
    };
}
