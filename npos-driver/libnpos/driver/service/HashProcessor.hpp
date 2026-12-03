#pragma once

/**
 * @file HashProcessor.hpp
 * @author Adrian Szczepanski
 * @date 01-10-2026
 */

#include <etl/optional.h>
#include <etl/string_view.h>
#include <etl/utility.h>
#include <etl/vector.h>
#include <etl/queue.h>

#include <libnpos/kernel/ipc/MessageStore.hpp>
#include <libnpos/driver/InterruptService.hpp>
#include <libnpos/sys/dev/msg/Hash.hpp>
#include <libnpos/sys/dev/msg/Open.hpp>
#include <libnpos/sys/dev/msg/Close.hpp>
#include <libnpos/driver/hal/Hash.hpp>

namespace npos::driver::service
{
    class HashProcessor : public InterruptService
    {
    public:
        HashProcessor(Api& api, InterruptQueueInt& interruptQueue, hal::Hash& hash, etl::string_view name);

        void handleRequest(kernel::ipc::Message& message) override;

        void handleResponse(kernel::ipc::Message& message) override;

        bool acceptsRequest(kernel::ipc::Message::Type type) const override;

        void onInterrupt(const hal::Interrupt& interrupt) override;

    protected:
        void open(kernel::ipc::Message& message);

        void close(kernel::ipc::Message& message);

    private:
        hal::Hash& hash;
        etl::string_view name;
        kernel::ipc::Oid owner = kernel::ipc::NULL_OID;
        kernel::ipc::MessageStore<sys::dev::msg::Hash> currentRequest;
    };
}
