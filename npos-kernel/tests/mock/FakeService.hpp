#pragma once

/**
 * @file FakeService.hpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <etl/vector.h>

#include <libnpos/kernel/ipc/Service.hpp>

namespace mock
{
    class FakeService : public npos::kernel::ipc::Service
    {
    public:
        explicit FakeService(Api& api, npos::kernel::ipc::Message::Type acceptedType = 0x1000)
            : npos::kernel::ipc::Service(api)
            , acceptedType(acceptedType)
        {
        }

        void initialize() override { initialized++; }
        void handleRequest(npos::kernel::ipc::Message& message) override { handled.push_back(&message); }
        void handleResponse(npos::kernel::ipc::Message& message) override { handledResponses.push_back(&message); }
        void handleUnknownRequest(npos::kernel::ipc::Message& message) override
        {
            handledUnknown.push_back(&message);
            npos::kernel::ipc::Service::handleUnknownRequest(message);
        }
        bool acceptsRequest(npos::kernel::ipc::Message::Type type) const override { return type == acceptedType; }

        npos::kernel::ipc::Message::Type acceptedType;
        int initialized = 0;
        etl::vector<npos::kernel::ipc::Message*, 16> handled;
        etl::vector<npos::kernel::ipc::Message*, 16> handledResponses;
        etl::vector<npos::kernel::ipc::Message*, 16> handledUnknown;
    };
}
