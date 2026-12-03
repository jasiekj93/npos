#pragma once

/**
 * @file Type.hpp
 * @author Adrian Szczepanski
 * @date 29-09-2026
 */

#include <libnpos/kernel/ipc/Message.hpp>

namespace npos::sys::dev::msg
{
    enum Type : kernel::ipc::Message::Type
    {
        OPEN = kernel::ipc::DEVICE_MESSAGE_TYPE,
        CLOSE,
        CLOCK,
        LED,
        HASH,
        BACKUP_REGISTERS,
        TRANSCIEVER,
        TIMER,
    };
}