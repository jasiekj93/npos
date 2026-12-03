#pragma once

/**
 * @file BackupStore.hpp
 * @author Adrian Szczepanski
 * @date 02-10-2026
 */

#include <etl/string_view.h>

#include <libnpos/kernel/ipc/Service.hpp>
#include <libnpos/sys/dev/msg/BackupRegisters.hpp>
#include <libnpos/sys/dev/msg/Open.hpp>
#include <libnpos/sys/dev/msg/Close.hpp>
#include <libnpos/driver/hal/BackupRegisters.hpp>

namespace npos::driver::service
{
    class BackupStore : public kernel::ipc::Service
    {
    public:
        BackupStore(Api& api, hal::BackupRegisters& backupRegisters, etl::string_view name);

        void handleRequest(kernel::ipc::Message& message) override;
        void handleResponse(kernel::ipc::Message& message) override;
        bool acceptsRequest(kernel::ipc::Message::Type type) const override;

    protected:
        void backupRead(sys::dev::msg::BackupRegisters& request);
        void backupWrite(sys::dev::msg::BackupRegisters& request);
        void open(kernel::ipc::Message& message);
        void close(kernel::ipc::Message& message);

    private:
        hal::BackupRegisters& backupRegisters;
        etl::string_view name;
        kernel::ipc::Oid owner;
    };
}
