#pragma once

/**
 * @file Api.hpp
 * @author Adrian Szczepanski
 * @date 14-10-2026
 */

#include <etl/string_view.h>

#include <libnpos/sys/log/LogStream.hpp>
#include <libnpos/sys/log/msg/RegisterName.hpp>

namespace npos::sys::log::api
{
    // Address of the service that collects the logs (e.g. a terminal), it sets the address when it is initialized.
    extern kernel::ipc::Oid recipient;

    LogStream syslog(kernel::ipc::Service& sender, Level level);
    void registerName(kernel::ipc::Service& sender, etl::string_view name);
}
