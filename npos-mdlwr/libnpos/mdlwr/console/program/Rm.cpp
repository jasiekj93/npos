/**
 * @file Rm.cpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include "Rm.hpp"

#include <libnpos/mdlwr/console/utils/Text.hpp>
#include <libnpos/mdlwr/fs/Api.hpp>
#include <libnpos/sys/fs/Api.hpp>

namespace npos::mdlwr::console::program
{
    Rm::Rm(Api& api)
        : utils::Command(api, "rm", "rm [-rf] <path>... - remove files and directories",
            "usage: rm [-rf] <path>...\r\n", "rf", 1)
    {
    }

    void Rm::handleResponse(npos::kernel::ipc::Message& message)
    {
        if(state == State::CHECKING and message.type == npos::sys::fs::msg::Type::STAT)
            return onChecked(static_cast<npos::sys::fs::msg::Stat&>(message).getStatus());

        if(state != State::REMOVING)
            return;

        if(message.type == npos::sys::fs::msg::Type::FILE_REMOVE)
        {
            auto status = static_cast<npos::sys::fs::msg::file::Remove&>(message).getStatus();
            onRemoved(npos::console::utils::text::describe(status), status == npos::sys::fs::msg::Status::SUCCESS);
        }
        else if(message.type == mdlwr::fs::msg::Type::DIR_REMOVE)
        {
            auto status = static_cast<mdlwr::fs::msg::dir::Remove&>(message).getStatus();
            onRemoved(npos::mdlwr::console::utils::text::describe(status), status == mdlwr::fs::msg::Status::SUCCESS);
        }
    }

    void Rm::begin()
    {
        operandsLeft = operands;
        next();
    }

    void Rm::next()
    {
        while(operandsLeft > 0)
        {
            operandsLeft--;
            operand = nextOperand();

            if(resolve(operand, path))
            {
                state = State::CHECKING;
                return stat(path);
            }

            error("cannot remove", operand, {}, "name too long");
        }

        state = State::IDLE;
        finish();
    }

    void Rm::onChecked(npos::sys::fs::msg::Status status)
    {
        if(status != npos::sys::fs::msg::Status::SUCCESS)
        {
            if(not (force and status == npos::sys::fs::msg::Status::NO_DIR_ENTRY))
                error("cannot remove", operand, {}, npos::console::utils::text::describe(status));

            return next();
        }

        auto view = etl::string_view(path.c_str(), path.size());
        state = State::REMOVING;

        if(info.type != npos::sys::fs::Info::DIRECTORY)
            return npos::sys::fs::api::file::remove(*this, view);

        if(not recursive)
        {
            error("cannot remove", operand, {}, "is a directory");
            return next();
        }

        fs::api::dir::remove(*this, view);
    }

    void Rm::onRemoved(const char* reason, bool success)
    {
        if(not success)
            error("cannot remove", operand, {}, reason);

        next();
    }
}
