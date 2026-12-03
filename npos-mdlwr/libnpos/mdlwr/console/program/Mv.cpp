/**
 * @file Mv.cpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include "Mv.hpp"

#include <libnpos/mdlwr/fs/Api.hpp>

namespace npos::mdlwr::console::program
{
    Mv::Mv(Api& api)
        : utils::Transfer(api, "mv", "mv <source>... <destination> - move files and directories",
            "usage: mv <source>... <destination>\r\n", "", "cannot move")
    {
    }

    npos::kernel::ipc::Message::Type Mv::send(bool directory, etl::string_view source, etl::string_view target)
    {
        if(directory)
        {
            fs::api::dir::move(*this, source, target);
            return fs::msg::Type::DIR_MOVE;
        }

        fs::api::file::move(*this, source, target);
        return fs::msg::Type::FILE_MOVE;
    }
}
