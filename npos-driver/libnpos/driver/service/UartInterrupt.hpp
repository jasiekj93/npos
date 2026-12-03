#pragma once

/**
 * @file UartInterrupt.hpp
 * @author Adrian Szczepanski
 * @date 02-10-2026
 */

#include <etl/string_view.h>

#include <libnpos/kernel/ipc/MessageStore.hpp>
#include <libnpos/driver/InterruptService.hpp>
#include <libnpos/sys/dev/msg/Transciever.hpp>
#include <libnpos/sys/dev/msg/Open.hpp>
#include <libnpos/sys/dev/msg/Close.hpp>
#include <libnpos/driver/hal/Uart.hpp>

namespace npos::driver::service
{
    class UartInterrupt : public InterruptService
    {
    public:
        UartInterrupt(Api& api, InterruptQueueInt& interruptQueue, hal::UartInterrupt& uart, etl::string_view name);

        void handleRequest(kernel::ipc::Message& message) override;

        void handleResponse(kernel::ipc::Message& message) override;

        bool acceptsRequest(kernel::ipc::Message::Type type) const override;

        void onInterrupt(const hal::Interrupt& interrupt) override;

    protected:
        void open(kernel::ipc::Message& message);

        void close(kernel::ipc::Message& message);

    private:
        hal::UartInterrupt& uart;
        etl::string_view name;
        kernel::ipc::Oid owner = kernel::ipc::NULL_OID;
        kernel::ipc::MessageStore<sys::dev::msg::Transciever> readRequest;
        kernel::ipc::MessageStore<sys::dev::msg::Transciever> writeRequest;
    };
}
