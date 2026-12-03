/**
 * @file FileWrite.cpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include "Write.hpp"

#include <libnpos/mdlwr/fs/utils/Status.hpp>

namespace npos::mdlwr::fs::service::file
{
    Write::Write(Api& api)
        : Operation(api, states, msg::Type::FILE_WRITE)
        , idle(*this)
        , opening(OPENING, *this, &Write::onOpened)
        , writing(WRITING, *this, &Write::onWritten)
        , closing(CLOSING, *this, &Write::onClosed)
    {
        states[IDLE] = &idle;
        states[OPENING] = &opening;
        states[WRITING] = &writing;
        states[CLOSING] = &closing;
    }

    Write::ID Write::begin(msg::file::Write& request)
    {
        if(not utils::assign(path, request.getPath()))
            return refuse(request, msg::Status::INVALID_PATH);

        current.store(request);
        input = request.getInput();
        file = kernel::ipc::NULL_OID;
        written = 0;
        result = msg::Status::SUCCESS;

        npos::sys::fs::api::file::open(*this, utils::view(path), npos::sys::fs::Flags::WRITE_ONLY | npos::sys::fs::Flags::CREATE |
            (request.getAppend() ? npos::sys::fs::Flags::APPEND : npos::sys::fs::Flags::TRUNCATE));
        return OPENING;
    }

    Write::ID Write::onOpened(npos::sys::fs::msg::file::Open& response)
    {
        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return finish(utils::fromFsStatus(response.getStatus(), msg::Status::DIR_NOT_FOUND));

        file = response.getOpened();
        return input.empty() ? close(msg::Status::SUCCESS) : writeNext();
    }

    Write::ID Write::onWritten(npos::sys::fs::msg::file::Write& response)
    {
        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return close(utils::fromFsStatus(response.getStatus(), msg::Status::DEVICE_ERROR));

        // The filesystem accepts nothing more, trying again would never end.
        if(response.getOutputLength() == 0)
            return close(msg::Status::NO_SPACE_LEFT);

        written += response.getOutputLength();

        return (written >= input.size()) ? close(msg::Status::SUCCESS) : writeNext();
    }

    Write::ID Write::onClosed(npos::sys::fs::msg::file::Close& response)
    {
        if(result == msg::Status::SUCCESS and response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            result = utils::fromFsStatus(response.getStatus(), msg::Status::DEVICE_ERROR);

        return finish(result);
    }

    Write::ID Write::writeNext()
    {
        npos::sys::fs::api::file::write(*this, file, etl::span<const uint8_t>(input.data() + written, input.size() - written));
        return WRITING;
    }

    Write::ID Write::close(msg::Status status)
    {
        result = status;
        npos::sys::fs::api::file::close(*this, file);
        return CLOSING;
    }
}
