#pragma once

/**
 * @file Open.hpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <etl/string_view.h>

#include <libnpos/sys/fs/msg/Type.hpp>
#include <libnpos/sys/fs/msg/Status.hpp>
#include <libnpos/kernel/ipc/Message.hpp>

namespace npos::sys::fs::msg::dir
{
    struct Open : public kernel::ipc::Message
    {
        // The path must be null terminated.
        explicit Open(etl::string_view path)
        {
            this->type = msg::Type::DIR_OPEN;
            this->input.data = reinterpret_cast<const uint8_t*>(path.data());
            this->input.size = path.size();
        }

        inline etl::string_view getPath() const
        {
            return etl::string_view(reinterpret_cast<const char*>(this->input.data), this->input.size);
        }

        inline kernel::ipc::Oid getOpened() const
        {
            return this->output.open.opened;
        }

        inline Open& setOpened(kernel::ipc::Oid opened)
        {
            this->output.open.opened = opened;
            return *this;
        }

        inline msg::Status getStatus() const
        {
            return static_cast<msg::Status>(this->output.status);
        }

        inline Open& setStatus(msg::Status status)
        {
            this->output.status = static_cast<kernel::ipc::Message::Status>(status);
            return *this;
        }
    };
}
