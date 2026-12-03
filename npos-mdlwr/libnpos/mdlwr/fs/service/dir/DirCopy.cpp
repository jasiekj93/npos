/**
 * @file DirCopy.cpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include "Copy.hpp"

namespace npos::mdlwr::fs::service::dir
{
    Copy::Copy(Api& api)
        : Operation(api, states, msg::Type::DIR_COPY)
        , idle(*this)
        , checkingSource(CHECKING_SOURCE, *this, &Copy::onSourceChecked)
        , checkingDestination(CHECKING_DESTINATION, *this, &Copy::onDestinationChecked)
        , making(MAKING, *this, &Copy::onMade)
        , opening(OPENING, *this, &Copy::onOpened)
        , reading(READING, *this, &Copy::onRead)
        , copying(COPYING, *this, &Copy::onFileCopied)
        , closing(CLOSING, *this, &Copy::onClosed)
    {
        states[IDLE] = &idle;
        states[CHECKING_SOURCE] = &checkingSource;
        states[CHECKING_DESTINATION] = &checkingDestination;
        states[MAKING] = &making;
        states[OPENING] = &opening;
        states[READING] = &reading;
        states[COPYING] = &copying;
        states[CLOSING] = &closing;
    }

    Copy::ID Copy::begin(msg::dir::Copy& request)
    {
        if(not utils::assign(source, request.getOldPath()) or not utils::assign(destination, request.getNewPath()))
            return refuse(request, msg::Status::INVALID_PATH);

        // Copying into itself would never end.
        if(utils::isInside(utils::view(source), utils::view(destination)))
            return refuse(request, msg::Status::INVALID_PATH);

        current.store(request);
        directory = kernel::ipc::NULL_OID;
        depth = 0;
        position[0] = 0;
        result = msg::Status::SUCCESS;

        npos::sys::fs::api::stat(*this, utils::view(source), info);
        return CHECKING_SOURCE;
    }

    Copy::ID Copy::onSourceChecked(npos::sys::fs::msg::Stat& response)
    {
        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return finish(utils::fromFsStatus(response.getStatus(), msg::Status::DIR_NOT_FOUND));

        if(info.type != npos::sys::fs::Info::DIRECTORY)
            return finish(msg::Status::NOT_A_DIRECTORY);

        npos::sys::fs::api::stat(*this, utils::view(destination), info);
        return CHECKING_DESTINATION;
    }

    Copy::ID Copy::onDestinationChecked(npos::sys::fs::msg::Stat& response)
    {
        if(response.getStatus() == npos::sys::fs::msg::Status::SUCCESS)
            return finish(msg::Status::ALREADY_EXISTS);

        if(response.getStatus() != npos::sys::fs::msg::Status::NO_DIR_ENTRY)
            return finish(utils::fromFsStatus(response.getStatus(), msg::Status::DEVICE_ERROR));

        return make();
    }

    Copy::ID Copy::onMade(npos::sys::fs::msg::dir::Make& response)
    {
        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return finish(utils::fromFsStatus(response.getStatus(), msg::Status::DIR_NOT_FOUND));

        return open();
    }

    Copy::ID Copy::onOpened(npos::sys::fs::msg::dir::Open& response)
    {
        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return finish(utils::fromFsStatus(response.getStatus(), msg::Status::DIR_NOT_FOUND));

        directory = response.getOpened();
        skipped = 0;
        return readNext();
    }

    Copy::ID Copy::onRead(npos::sys::fs::msg::dir::Read& response)
    {
        if(response.getStatus() == npos::sys::fs::msg::Status::END_OF_DIRECTORY)
            return close(After::LEAVE);

        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return fail(utils::fromFsStatus(response.getStatus(), msg::Status::DEVICE_ERROR));

        // Entries of this level that were already handled before the directory was reopened.
        if(skipped < position[depth])
        {
            skipped++;
            return readNext();
        }

        // Entries read from now on, until the directory is reopened, are all new.
        skipped = ++position[depth];
        sourceLength = source.size();
        destinationLength = destination.size();

        if(not utils::append(source, info.getName()) or not utils::append(destination, info.getName()))
            return fail(msg::Status::INVALID_PATH);

        if(info.type == npos::sys::fs::Info::DIRECTORY)
        {
            if(depth + 1 >= MAX_DEPTH)
                return fail(msg::Status::INVALID_PATH);

            return close(After::ENTER_ENTRY);
        }

        api::file::copy(*this, utils::view(source), utils::view(destination));
        return COPYING;
    }

    Copy::ID Copy::onFileCopied(msg::file::Copy& response)
    {
        source.resize(sourceLength);
        destination.resize(destinationLength);

        if(response.getStatus() != msg::Status::SUCCESS)
            return fail(response.getStatus());

        return readNext();
    }

    Copy::ID Copy::onClosed(npos::sys::fs::msg::dir::Close& response)
    {
        if(after == After::FAIL)
            return finish(result);

        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return finish(utils::fromFsStatus(response.getStatus(), msg::Status::DEVICE_ERROR));

        if(after == After::ENTER_ENTRY)
        {
            position[++depth] = 0;
            return make();
        }

        if(depth == 0)
            return finish(msg::Status::SUCCESS);

        depth--;
        utils::removeLast(source);
        utils::removeLast(destination);
        return open();
    }

    Copy::ID Copy::make()
    {
        npos::sys::fs::api::dir::make(*this, utils::view(destination));
        return MAKING;
    }

    Copy::ID Copy::open()
    {
        npos::sys::fs::api::dir::open(*this, utils::view(source));
        return OPENING;
    }

    Copy::ID Copy::readNext()
    {
        npos::sys::fs::api::dir::read(*this, directory, info);
        return READING;
    }

    Copy::ID Copy::close(After next)
    {
        after = next;
        npos::sys::fs::api::dir::close(*this, directory);
        directory = kernel::ipc::NULL_OID;
        return CLOSING;
    }

    Copy::ID Copy::fail(msg::Status status)
    {
        result = status;
        return close(After::FAIL);
    }
}
