#pragma once

/**
 * @file Count.hpp
 * @author Adrian Szczepanski
 * @date 24-11-2026
 */

#include <libnpos/kernel/ipc/Service.hpp>
#include <libnpos/kernel/ipc/MessageStore.hpp>
#include <libnpos/sys/fs/Api.hpp>
#include <libnpos/mdlwr/fs/msg/dir/Count.hpp>

namespace npos::mdlwr::fs::service::dir
{
    class Count : public kernel::ipc::Service
    {
    public:
        Count(Api& api);

        void handleRequest(kernel::ipc::Message& message) override;
        void handleResponse(kernel::ipc::Message& message) override;
        bool acceptsRequest(kernel::ipc::Message::Type type) const override;

    protected:
        void onDirOpen(npos::sys::fs::msg::dir::Open& response);
        void onDirRead(npos::sys::fs::msg::dir::Read& response);
        void onDirClose(npos::sys::fs::msg::dir::Close& response);

    private:
        kernel::ipc::MessageStore<msg::dir::Count> currentRequest;
        kernel::ipc::Oid directory;
        npos::sys::fs::Info info;
        unsigned count;
        bool operationError;
    };
}
