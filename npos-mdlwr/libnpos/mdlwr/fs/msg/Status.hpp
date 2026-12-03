#pragma once

/**
 * @file Status.hpp
 * @author Adrian Szczepanski
 * @date 19-11-2026
 */

#include <libnpos/kernel/ipc/Message.hpp>

namespace npos::mdlwr::fs::msg
{
    enum Status : kernel::ipc::Message::Status
    {
        SUCCESS = 0,
        FILE_NOT_FOUND,
        DIR_NOT_FOUND,
        DEVICE_ERROR,
        BUFFER_TOO_SMALL,
        BUSY,
        ALREADY_EXISTS,
        NOT_A_FILE,
        NOT_A_DIRECTORY,
        NO_SPACE_LEFT,
        INVALID_PATH
    };
}