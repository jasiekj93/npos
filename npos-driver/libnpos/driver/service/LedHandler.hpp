#pragma once

/**
 * @file LedHandler.hpp
 * @author Adrian Szczepanski
 * @date 01-10-2026
 */

#include <etl/string_view.h>
#include <etl/vector.h>

#include <libnpos/kernel/ipc/Service.hpp>
#include <libnpos/sys/dev/msg/Led.hpp>
#include <libnpos/sys/dev/msg/Open.hpp>
#include <libnpos/sys/dev/msg/Close.hpp>
#include <libnpos/driver/hal/Led.hpp>

namespace npos::driver::service
{
    class LedHandler : public kernel::ipc::Service
    {
    public:
        using Leds = etl::ivector<hal::Led*>;

        LedHandler(Api& api, Leds& leds, etl::string_view name);

        void handleRequest(kernel::ipc::Message& message) override;
        void handleResponse(kernel::ipc::Message& message) override;
        bool acceptsRequest(kernel::ipc::Message::Type type) const override;

    protected:
        void open(kernel::ipc::Message& message);
        void close(kernel::ipc::Message& message);

    private:
        Leds& leds;
        etl::string_view name;
        kernel::ipc::Oid owner = kernel::ipc::NULL_OID;
    };
}
