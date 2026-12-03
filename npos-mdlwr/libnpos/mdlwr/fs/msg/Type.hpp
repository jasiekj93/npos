#pragma once

/**
 * @file Type.hpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include <libnpos/kernel/ipc/Message.hpp>

namespace npos::mdlwr::fs::msg 
{
    enum Type : kernel::ipc::Message::Type
    {
        FILE_COPY = kernel::ipc::DRIVER_MESSAGE_TYPE,
        FILE_MOVE,
        FILE_READ,
        FILE_WRITE,
        DIR_COUNT,
        DIR_MOVE,
        DIR_COPY,
        DIR_REMOVE,

        UNUSED
    };
}