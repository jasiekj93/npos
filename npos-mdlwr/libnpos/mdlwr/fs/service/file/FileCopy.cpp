/**
 * @file FileCopy.cpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include "Copy.hpp"

#include <libnpos/mdlwr/fs/utils/Status.hpp>

namespace npos::mdlwr::fs::service::file
{
    Copy::Copy(Api& api, etl::span<uint8_t> buffer)
        : Operation(api, states, msg::Type::FILE_COPY)
        , buffer(buffer)
        , idle(*this)
        , openingSource(OPENING_SOURCE, *this, &Copy::onSourceOpened)
        , openingDestination(OPENING_DESTINATION, *this, &Copy::onDestinationOpened)
        , reading(READING, *this, &Copy::onRead)
        , writing(WRITING, *this, &Copy::onWritten)
        , closing(CLOSING, *this, &Copy::onClosed)
    {
        states[IDLE] = &idle;
        states[OPENING_SOURCE] = &openingSource;
        states[OPENING_DESTINATION] = &openingDestination;
        states[READING] = &reading;
        states[WRITING] = &writing;
        states[CLOSING] = &closing;
    }

    Copy::ID Copy::begin(msg::file::Copy& request)
    {
        if(not utils::assign(source, request.getOldPath()) or not utils::assign(destination, request.getNewPath()))
            return refuse(request, msg::Status::INVALID_PATH);

        current.store(request);
        sourceFile = destinationFile = kernel::ipc::NULL_OID;
        result = msg::Status::SUCCESS;

        npos::sys::fs::api::file::open(*this, utils::view(source), npos::sys::fs::Flags::READ_ONLY);
        return OPENING_SOURCE;
    }

    Copy::ID Copy::onSourceOpened(npos::sys::fs::msg::file::Open& response)
    {
        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return fail(utils::fromFsStatus(response.getStatus(), msg::Status::FILE_NOT_FOUND));

        sourceFile = response.getOpened();
        sourceFileSize = response.getSize();

        // Truncating the destination would destroy the source.
        if(source == destination)
            return fail(msg::Status::SUCCESS);

        npos::sys::fs::api::file::open(*this, utils::view(destination),
            npos::sys::fs::Flags::WRITE_ONLY | npos::sys::fs::Flags::CREATE | npos::sys::fs::Flags::TRUNCATE);
        return OPENING_DESTINATION;
    }

    Copy::ID Copy::onDestinationOpened(npos::sys::fs::msg::file::Open& response)
    {
        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return fail(utils::fromFsStatus(response.getStatus(), msg::Status::DIR_NOT_FOUND));

        destinationFile = response.getOpened();
        return readNext();
    }

    Copy::ID Copy::onRead(npos::sys::fs::msg::file::Read& response)
    {
        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return fail(utils::fromFsStatus(response.getStatus(), msg::Status::DEVICE_ERROR));

        length = response.getOutputLength();

        if(length == 0)
            return fail(msg::Status::SUCCESS);

        npos::sys::fs::api::file::write(*this, destinationFile, etl::span<const uint8_t>(buffer.data(), length));
        return WRITING;
    }

    Copy::ID Copy::onWritten(npos::sys::fs::msg::file::Write& response)
    {
        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return fail(utils::fromFsStatus(response.getStatus(), msg::Status::DEVICE_ERROR));

        if(response.getOutputLength() < length)
            return fail(msg::Status::NO_SPACE_LEFT);

        return readNext();
    }

    Copy::ID Copy::onClosed(npos::sys::fs::msg::file::Close& response)
    {
        if(result == msg::Status::SUCCESS and response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            result = utils::fromFsStatus(response.getStatus(), msg::Status::DEVICE_ERROR);

        return closeNext();
    }

    Copy::ID Copy::readNext()
    {
        npos::sys::fs::api::file::read(*this, sourceFile, buffer.size(), buffer);
        return READING;
    }

    Copy::ID Copy::fail(msg::Status status)
    {
        result = status;
        return closeNext();
    }

    Copy::ID Copy::closeNext()
    {
        auto& handle = (destinationFile != kernel::ipc::NULL_OID) ? destinationFile : sourceFile;

        if(handle == kernel::ipc::NULL_OID)
            return finish(result, sourceFileSize);

        auto file = handle;
        handle = kernel::ipc::NULL_OID;
        npos::sys::fs::api::file::close(*this, file);
        return CLOSING;
    }
}
