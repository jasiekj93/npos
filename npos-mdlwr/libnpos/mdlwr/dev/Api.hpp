#pragma once

/**
 * @file Api.hpp
 * @author Adrian Szczepanski
 * @date 19-11-2026
 */

#include <libnpos/kernel/ipc/Service.hpp>
#include <libnpos/mdlwr/dev/msg/FileHash.hpp>

namespace npos::mdlwr::dev::api
{
    inline void fileHash(kernel::ipc::Service& sender, etl::string_view path, etl::span<uint8_t> output)
    {
        npos::mdlwr::dev::msg::FileHash request(path, output);
        sender.getApi().send(sender, request);
    }
}
