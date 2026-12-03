#pragma once

/**
 * @file Type.hpp
 * @author Adrian Szczepanski
 * @date 14-10-2026
 */

#include <libnpos/kernel/ipc/Message.hpp>

namespace npos::cli::msg
{
    enum Type : kernel::ipc::Message::Type
    {
        SYSLOG = kernel::ipc::CLI_MESSAGE_TYPE,
        REGISTER_NAME,
    };
}