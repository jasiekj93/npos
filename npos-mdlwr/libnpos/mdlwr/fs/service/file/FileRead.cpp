/**
 * @file FileRead.cpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include "Read.hpp"

#include <libnpos/mdlwr/fs/utils/Status.hpp>

namespace npos::mdlwr::fs::service::file
{
    Read::Read(Api& api)
        : Operation(api, states, msg::Type::FILE_READ)
        , idle(*this)
        , opening(OPENING, *this, &Read::onOpened)
        , reading(READING, *this, &Read::onRead)
        , closing(CLOSING, *this, &Read::onClosed)
    {
        states[IDLE] = &idle;
        states[OPENING] = &opening;
        states[READING] = &reading;
        states[CLOSING] = &closing;
    }

    Read::ID Read::begin(msg::file::Read& request)
    {
        if(not utils::assign(path, request.getPath()))
            return refuse(request, msg::Status::INVALID_PATH);

        current.store(request);
        output = request.getOutput();
        file = kernel::ipc::NULL_OID;
        size = total = 0;
        result = msg::Status::SUCCESS;

        npos::sys::fs::api::file::open(*this, utils::view(path), npos::sys::fs::Flags::READ_ONLY);
        return OPENING;
    }

    Read::ID Read::onOpened(npos::sys::fs::msg::file::Open& response)
    {
        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return respond(utils::fromFsStatus(response.getStatus(), msg::Status::FILE_NOT_FOUND));

        file = response.getOpened();
        size = response.getSize();

        if(size > output.size())
            return close(msg::Status::BUFFER_TOO_SMALL);

        return (size == 0) ? close(msg::Status::SUCCESS) : readNext();
    }

    Read::ID Read::onRead(npos::sys::fs::msg::file::Read& response)
    {
        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return close(utils::fromFsStatus(response.getStatus(), msg::Status::DEVICE_ERROR));

        total += response.getOutputLength();

        // A file that got shorter in the meantime ends the reading early.
        if(response.getOutputLength() == 0 or total >= size)
            return close(msg::Status::SUCCESS);

        return readNext();
    }

    Read::ID Read::onClosed(npos::sys::fs::msg::file::Close& response)
    {
        if(result == msg::Status::SUCCESS and response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            result = utils::fromFsStatus(response.getStatus(), msg::Status::DEVICE_ERROR);

        return respond(result);
    }

    Read::ID Read::readNext()
    {
        auto remaining = size - total;
        npos::sys::fs::api::file::read(*this, file, remaining, etl::span<uint8_t>(output.data() + total, remaining));
        return READING;
    }

    Read::ID Read::close(msg::Status status)
    {
        result = status;
        npos::sys::fs::api::file::close(*this, file);
        return CLOSING;
    }

    Read::ID Read::respond(msg::Status status)
    {
        if(auto* request = current.release())
            getApi().respond(request->setOutputLength(status == msg::Status::SUCCESS ? total : 0).setStatus(status));

        return IDLE;
    }
}
