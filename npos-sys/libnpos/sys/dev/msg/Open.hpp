#pragma once

/**
 * @file Open.hpp
 * @author Adrian Szczepanski
 * @date 29-09-2026
 */

#include <etl/string_view.h>

#include <libnpos/sys/dev/msg/Type.hpp>
#include <libnpos/kernel/ipc/Message.hpp>

namespace npos::sys::dev::msg
{
    struct Open : public kernel::ipc::Message
    {
        enum Status : kernel::ipc::Message::Status
        {
            SUCCESS = 0x00,
            NOT_FOUND = 0x01,
            INIT_FAILURE = 0x02,
            LOCKED = 0x03,
            ALREADY_OPENED = 0x04
        };

        Open(etl::string_view name)
        {
            this->type = msg::Type::OPEN;
            this->input.data = reinterpret_cast<const uint8_t*>(name.data());
            this->input.size = name.size();
        }

        inline etl::string_view getName() const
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

        inline Status getStatus() const
        {
            return static_cast<Status>(this->output.status);
        }

        inline Open& setStatus(Status status)
        {
            this->output.status = static_cast<kernel::ipc::Message::Status>(status);
            return *this;
        }
    };
}