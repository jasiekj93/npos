#pragma once

/**
 * @file Type.hpp
 * @author Adrian Szczepanski
 * @date 29-09-2026
 */

#include <libnpos/kernel/ipc/Message.hpp>

namespace npos::sys::fs::msg
{
    enum Type : kernel::ipc::Message::Type
    {
        FILE_OPEN = kernel::ipc::FILESYSTEM_MESSAGE_TYPE,
        FILE_CLOSE,
        FILE_READ,
        FILE_WRITE,
        FILE_REMOVE,
        DIR_OPEN,
        DIR_CLOSE,
        DIR_READ,
        DIR_MAKE,
        DIR_REMOVE,
        STAT,
        RENAME,
    };
}