#pragma once

/**
 * @file UartPolling.hpp
 * @author Adrian Szczepanski
 * @date 02-10-2026
 */

#include <etl/string_view.h>

#include <libnpos/kernel/ipc/Service.hpp>
#include <libnpos/sys/dev/msg/Transciever.hpp>
#include <libnpos/sys/dev/msg/Open.hpp>
#include <libnpos/sys/dev/msg/Close.hpp>
#include <libnpos/driver/hal/Uart.hpp>

namespace npos::driver::service
{
    class UartPolling : public kernel::ipc::Service
    {
    public:
        UartPolling(Api& api, hal::UartPolling& uart, etl::string_view name);

        void handleRequest(kernel::ipc::Message& message) override;
        void handleResponse(kernel::ipc::Message& message) override;
        bool acceptsRequest(kernel::ipc::Message::Type type) const override;

    protected:
        void read(sys::dev::msg::Transciever& request);
        void write(sys::dev::msg::Transciever& request);
        void open(kernel::ipc::Message& message);
        void close(kernel::ipc::Message& message);

    private:
        hal::UartPolling& uart;
        etl::string_view name;
        kernel::ipc::Oid owner = kernel::ipc::NULL_OID;
    };
}
