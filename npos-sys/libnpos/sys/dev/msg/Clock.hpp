#pragma once

/**
 * @file Clock.hpp
 * @author Adrian Szczepanski
 * @date 27-09-2026
 */

#include <libnpos/kernel/ipc/Message.hpp>
#include <libnpos/sys/dev/msg/Type.hpp>
#include <libnpos/sys/dev/Timestamp.hpp>

namespace npos::sys::dev::msg
{
    struct Clock : public kernel::ipc::Message
    {
        enum Operation : kernel::ipc::Message::Input::Attributes::Mode
        {
            GET_TIME,
            SET_TIME
        };

        enum Status : kernel::ipc::Message::Status
        {
            SUCCESS,
            DEVICE_FAILURE,
            INVALID_TIMESTAMP,
            NOT_INITIALIZED,
            LOCKED
        };

        Clock(kernel::ipc::Oid oid, Operation operation, Timestamp timestamp = 0)
        {
            this->recipient = oid;
            this->type = msg::Type::CLOCK;
            this->input.attributes.mode = operation;
            this->input.attributes.value = timestamp;
        }

        inline Timestamp getInputTimestamp() const
        {
            return this->input.attributes.value;
        }

        inline Timestamp getOutputTimestamp() const
        {
            return this->output.attributes.value;
        }

        inline Clock& setOutputTimestamp(Timestamp timestamp)
        {
            this->output.attributes.value = timestamp;
            return *this;
        }

        inline Operation getOperation() const
        {
            return static_cast<Operation>(this->input.attributes.mode);
        }

        inline Status getStatus() const
        {
            return static_cast<Status>(this->output.status);
        }

        inline Clock& setStatus(Status status)
        {
            this->output.status = static_cast<kernel::ipc::Message::Status>(status);
            return *this;
        }
    };
}