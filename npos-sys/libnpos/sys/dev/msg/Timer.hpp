#pragma once

/**
 * @file TimerRegister.hpp
 * @author Adrian Szczepanski
 * @date 02-10-2026
 */

#include <libnpos/kernel/ipc/Message.hpp>
#include <libnpos/sys/dev/Tick.hpp>
#include <libnpos/sys/dev/msg/Type.hpp>

namespace npos::sys::dev::msg
{
    struct Timer : public kernel::ipc::Message
    {
        enum Mode : kernel::ipc::Message::Input::Attributes::Mode
        {
            SINGLE_SHOT,
            REPEATING,
        };

        enum Status : kernel::ipc::Message::Status
        {
            SUCCESS,
            NO_MEMORY
        };

        Timer(kernel::ipc::Oid sender, Mode mode, Tick interval)
        {
            this->type = msg::Type::TIMER;
            this->input.link.target = sender;
            this->input.link.attributes.mode = static_cast<kernel::ipc::Message::Input::Attributes::Mode>(mode);
            this->input.link.attributes.value = static_cast<kernel::ipc::Message::Input::Attributes::Value>(interval);
        }

        inline Mode getMode() const
        {
            return static_cast<Mode>(this->input.link.attributes.mode);
        }

        inline Tick getInterval() const
        {
            return static_cast<Tick>(this->input.link.attributes.value);
        }

        inline kernel::ipc::Oid getTarget() const
        {
            return this->input.link.target;
        }

        inline Status getStatus() const
        {
            return static_cast<Status>(this->output.status);
        }

        inline Timer& setStatus(Status status)
        {
            this->output.status = static_cast<kernel::ipc::Message::Status>(status);
            return *this;
        }

        inline Tick getEventTick() const
        {
            return static_cast<Tick>(this->output.attributes.value);
        }

        inline Timer& setEventTick(Tick tick)
        {
            this->output.attributes.value = static_cast<kernel::ipc::Message::Input::Attributes::Value>(tick);
            return *this;
        }
    };
}