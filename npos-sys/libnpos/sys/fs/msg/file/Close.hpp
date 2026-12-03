#pragma once

/**
 * @file Close.hpp
 * @author Adrian Szczepanski
 * @date 12-10-2026
 */

#include <libnpos/kernel/ipc/Message.hpp>
#include <libnpos/sys/fs/msg/Type.hpp>
#include <libnpos/sys/fs/msg/Status.hpp>

namespace npos::sys::fs::msg::file
{
    struct Close : public kernel::ipc::Message
    {
        Close(kernel::ipc::Oid file)
        {
            this->recipient = file;
            this->type = msg::Type::FILE_CLOSE;
        }

        inline kernel::ipc::Oid getFile() const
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