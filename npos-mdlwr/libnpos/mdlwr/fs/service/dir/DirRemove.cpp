/**
 * @file DirRemove.cpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include "Remove.hpp"

namespace npos::mdlwr::fs::service::dir
{
    Remove::Remove(Api& api)
        : Operation(api, states, msg::Type::DIR_REMOVE)
        , idle(*this)
        , opening(OPENING, *this, &Remove::onOpened)
        , reading(READING, *this, &Remove::onRead)
        , closing(CLOSING, *this, &Remove::onClosed)
        , removingFile(REMOVING_FILE, *this, &Remove::onFileRemoved)
        , removingDirectory(REMOVING_DIRECTORY, *this, &Remove::onDirectoryRemoved)
    {
        states[IDLE] = &idle;
        states[OPENING] = &opening;
        states[READING] = &reading;
        states[CLOSING] = &closing;
        states[REMOVING_FILE] = &removingFile;
        states[REMOVING_DIRECTORY] = &removingDirectory;
    }

    Remove::ID Remove::begin(msg::dir::Remove& request)
    {
        // The root directory cannot be removed, emptying it would be a surprise.
        if(not utils::assign(path, request.getOldPath()) or path == "/")
            return refuse(request, msg::Status::INVALID_PATH);

        current.store(request);
        depth = 0;
        directory = kernel::ipc::NULL_OID;
        result = msg::Status::SUCCESS;

        return open();
    }

    Remove::ID Remove::onOpened(npos::sys::fs::msg::dir::Open& response)
    {
        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return finish(utils::fromFsStatus(response.getStatus(), msg::Status::DIR_NOT_FOUND));

        directory = response.getOpened();
        npos::sys::fs::api::dir::read(*this, directory, entry);
        return READING;
    }

    Remove::ID Remove::onRead(npos::sys::fs::msg::dir::Read& response)
    {
        switch(response.getStatus())
        {
        case npos::sys::fs::msg::Status::SUCCESS:
            return close(After::REMOVE_ENTRY);
        case npos::sys::fs::msg::Status::END_OF_DIRECTORY:
            return close(After::REMOVE_DIRECTORY);
        default:
            result = utils::fromFsStatus(response.getStatus(), msg::Status::DEVICE_ERROR);
            return close(After::FAIL);
        }
    }

    Remove::ID Remove::onClosed(npos::sys::fs::msg::dir::Close& response)
    {
        if(after == After::FAIL)
            return finish(result);

        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return finish(utils::fromFsStatus(response.getStatus(), msg::Status::DEVICE_ERROR));

        if(after == After::REMOVE_DIRECTORY)
        {
            npos::sys::fs::api::dir::remove(*this, utils::view(path));
            return REMOVING_DIRECTORY;
        }

        if(not utils::append(path, entry.getName()))
            return finish(msg::Status::INVALID_PATH);

        if(entry.type == npos::sys::fs::Info::DIRECTORY)
        {
            depth++;
            return open();
        }

        npos::sys::fs::api::file::remove(*this, utils::view(path));
        return REMOVING_FILE;
    }

    Remove::ID Remove::onFileRemoved(npos::sys::fs::msg::file::Remove& response)
    {
        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return finish(utils::fromFsStatus(response.getStatus(), msg::Status::DEVICE_ERROR));

        utils::removeLast(path);
        return open();
    }

    Remove::ID Remove::onDirectoryRemoved(npos::sys::fs::msg::dir::Remove& response)
    {
        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return finish(utils::fromFsStatus(response.getStatus(), msg::Status::DEVICE_ERROR));

        if(depth == 0)
            return finish(msg::Status::SUCCESS);

        depth--;
        utils::removeLast(path);
        return open();
    }

    Remove::ID Remove::open()
    {
        npos::sys::fs::api::dir::open(*this, utils::view(path));
        return OPENING;
    }

    Remove::ID Remove::close(After next)
    {
        after = next;
        npos::sys::fs::api::dir::close(*this, directory);
        directory = kernel::ipc::NULL_OID;
        return CLOSING;
    }
}
