#pragma once

/**
 * @file Close.hpp
 * @author Adrian Szczepanski
 * @date 13-11-2026
 */

#include <libnpos/kernel/ipc/Message.hpp>
#include <libnpos/sys/dev/Tick.hpp>
#include <libnpos/sys/dev/msg/Type.hpp>

namespace npos::sys::dev::msg
{
    struct Close : public kernel::ipc::Message
    {
        enum Status : kernel::ipc::Message::Status
        {
            SUCCESS = 0x00,
            DEVICE_ERROR = 0x01,
            NOT_INITIALIZED = 0x02,
            LOCKED = 0x03
        };

        Close(kernel::ipc::Oid recipient)
        {
            this->type = msg::Type::CLOSE;
            this->recipient = recipient;
        }

        inline Status getStatus() const
        {
            return static_cast<Status>(this->output.status);
        }

        inline Close& setStatus(Status status)
        {
            this->output.status = static_cast<kernel::ipc::Message::Status>(status);
            return *this;
        }
    };
}