/**
 * @file Cp.cpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include "Cp.hpp"

#include <libnpos/mdlwr/fs/Api.hpp>

namespace npos::mdlwr::console::program
{
    Cp::Cp(Api& api)
        : utils::Transfer(api, "cp", "cp [-r] <source>... <destination> - copy files and directories",
            "usage: cp [-r] <source>... <destination>\r\n", "r", "cannot copy")
    {
    }

    npos::kernel::ipc::Message::Type Cp::send(bool directory, etl::string_view source, etl::string_view target)
    {
        if(directory)
        {
            fs::api::dir::copy(*this, source, target);
            return fs::msg::Type::DIR_COPY;
        }

        fs::api::file::copy(*this, source, target);
        return fs::msg::Type::FILE_COPY;
    }
}
