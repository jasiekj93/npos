#pragma once

/**
 * @file Close.hpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <libnpos/sys/fs/msg/Type.hpp>
#include <libnpos/sys/fs/msg/Status.hpp>
#include <libnpos/kernel/ipc/Message.hpp>

namespace npos::sys::fs::msg::dir
{
    struct Close : public kernel::ipc::Message
    {
        explicit Close(kernel::ipc::Oid dir)
        {
            this->recipient = dir;
            this->type = msg::Type::DIR_CLOSE;
        }

        inline kernel::ipc::Oid getDir() const
        {
            return this->recipient;
        }

        inline msg::Status getStatus() const
        {
            return static_cast<msg::Status>(this->output.status);
        }

        inline Close& setStatus(msg::Status status)
        {
            this->output.status = static_cast<kernel::ipc::Message::Status>(status);
            return *this;
        }
    };
}
