#pragma once

/**
 * @file Api.hpp
 * @author Adrian Szczepanski
 * @date 14-10-2026
 */

#include <etl/string_view.h>

#include <libnpos/cli/utils/LogStream.hpp>
#include <libnpos/cli/msg/RegisterName.hpp>

namespace npos::cli::api
{
    // Address of the terminal, set by the terminal when it is initialized.
    extern kernel::ipc::Oid recipient;

    utils::LogStream syslog(kernel::ipc::Service& sender, log::Level level);
    void registerName(kernel::ipc::Service& sender, etl::string_view name);
}
