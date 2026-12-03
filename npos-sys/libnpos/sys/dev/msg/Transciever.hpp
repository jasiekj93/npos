#pragma once

/**
 * @file Transciever.hpp
 * @author Adrian Szczepanski
 * @date 02-10-2026
 */

#include <etl/span.h>

#include <libnpos/kernel/ipc/Message.hpp>
#include <libnpos/sys/dev/msg/Type.hpp>

namespace npos::sys::dev::msg
{
    struct Transciever : public kernel::ipc::Message
    {
        enum Operation : kernel::ipc::Message::Input::ReadWrite::Mode
        {
            READ,
            WRITE
        };

        enum Status : kernel::ipc::Message::Status
        {
            SUCCESS,
            BUSY,
            NOT_INITIALIZED,
            LOCKED,
            DEVICE_ERROR
        };

        using Length = kernel::ipc::Message::Input::ReadWrite::Length;

        Transciever(kernel::ipc::Oid oid, Operation operation, Length length, etl::span<uint8_t> buffer)
        {
            this->recipient = oid;
            this->type = msg::Type::TRANSCIEVER;
            this->input.readWrite.mode = operation;
            this->input.readWrite.length = length;

            if(operation == READ)
            {
                this->output.data = buffer.data();
                this->output.size = length;
            }
            else
            {
                this->input.data = buffer.data();
                this->input.size = length;
            }
        }

        inline Operation getOperation() const
        {
            return static_cast<Operation>(this->input.readWrite.mode);
        }

        inline Length getInputLength() const
        {
            return this->input.readWrite.length;
        }

        inline Length getOutputLength() const
        {
            return this->output.readWrite.length;
        }

        inline Transciever& setOutputLength(Length length)
        {
            this->output.readWrite.length = length;
            return *this;
        }

        inline Status getStatus() const
        {
            return static_cast<Status>(this->output.status);
        }

        inline Transciever& setStatus(Status status)
        {
            this->output.status = static_cast<kernel::ipc::Message::Status>(status);
            return *this;
        }

        inline etl::span<const uint8_t> getInputBuffer() const
        {
            return etl::span<const uint8_t>(this->input.data, this->input.size);
        }

        inline etl::span<uint8_t> getOutputBuffer() const
        {
            return etl::span<uint8_t>(this->output.data, this->output.size);
        }
    };
}