/**
 * @file StatusUtils.cpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include "Status.hpp"

namespace npos::mdlwr::fs::utils
{
    msg::Status fromFsStatus(npos::sys::fs::msg::Status status, msg::Status notFound)
    {
        switch(status)
        {
        case npos::sys::fs::msg::Status::SUCCESS:
            return msg::Status::SUCCESS;
        case npos::sys::fs::msg::Status::NO_DIR_ENTRY:
            return notFound;
        case npos::sys::fs::msg::Status::ENTRY_EXISTS:
        case npos::sys::fs::msg::Status::DIRECTORY_NOT_EMPTY:
            return msg::Status::ALREADY_EXISTS;
        case npos::sys::fs::msg::Status::NOT_A_DIRECTORY:
            return msg::Status::NOT_A_DIRECTORY;
        case npos::sys::fs::msg::Status::IS_A_DIRECTORY:
            return msg::Status::NOT_A_FILE;
        case npos::sys::fs::msg::Status::NO_SPACE_LEFT:
        case npos::sys::fs::msg::Status::FILE_TOO_LARGE:
            return msg::Status::NO_SPACE_LEFT;
        case npos::sys::fs::msg::Status::NAME_TOO_LONG:
        case npos::sys::fs::msg::Status::INVALID_PARAMETER:
            return msg::Status::INVALID_PATH;
        default:
            return msg::Status::DEVICE_ERROR;
        }
    }
}
