/**
 * @file DirMove.cpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include "Move.hpp"

namespace npos::mdlwr::fs::service::dir
{
    Move::Move(Api& api)
        : Operation(api, states, msg::Type::DIR_MOVE)
        , idle(*this)
        , checkingSource(CHECKING_SOURCE, *this, &Move::onSourceChecked)
        , checkingDestination(CHECKING_DESTINATION, *this, &Move::onDestinationChecked)
        , renaming(RENAMING, *this, &Move::onRenamed)
    {
        states[IDLE] = &idle;
        states[CHECKING_SOURCE] = &checkingSource;
        states[CHECKING_DESTINATION] = &checkingDestination;
        states[RENAMING] = &renaming;
    }

    Move::ID Move::begin(msg::dir::Move& request)
    {
        if(not utils::assign(source, request.getOldPath()) or not utils::assign(destination, request.getNewPath()))
            return refuse(request, msg::Status::INVALID_PATH);

        if(utils::isInside(utils::view(source), utils::view(destination)))
            return refuse(request, msg::Status::INVALID_PATH);

        current.store(request);

        npos::sys::fs::api::stat(*this, utils::view(source), info);
        return CHECKING_SOURCE;
    }

    Move::ID Move::onSourceChecked(npos::sys::fs::msg::Stat& response)
    {
        if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
            return finish(utils::fromFsStatus(response.getStatus(), msg::Status::DIR_NOT_FOUND));

        if(info.type != npos::sys::fs::Info::DIRECTORY)
            return finish(msg::Status::NOT_A_DIRECTORY);

        npos::sys::fs::api::stat(*this, utils::view(destination), info);
        return CHECKING_DESTINATION;
    }

    Move::ID Move::onDestinationChecked(npos::sys::fs::msg::Stat& response)
    {
        if(response.getStatus() == npos::sys::fs::msg::Status::SUCCESS)
            return finish(msg::Status::ALREADY_EXISTS);

        if(response.getStatus() != npos::sys::fs::msg::Status::NO_DIR_ENTRY)
            return finish(utils::fromFsStatus(response.getStatus(), msg::Status::DEVICE_ERROR));

        npos::sys::fs::api::rename(*this, utils::view(source), utils::view(destination));
        return RENAMING;
    }

    Move::ID Move::onRenamed(npos::sys::fs::msg::Rename& response)
    {
        return finish(utils::fromFsStatus(response.getStatus(), msg::Status::DIR_NOT_FOUND));
    }
}
