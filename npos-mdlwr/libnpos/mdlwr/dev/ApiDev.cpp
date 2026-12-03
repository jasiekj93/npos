/**
 * @file ApiDev.cpp
 * @author Adrian Szczepanski
 * @date 19-11-2026
 */

#include "Api.hpp"

namespace npos::mdlwr::dev::api
{
    void fileHash(kernel::ipc::Service& sender, etl::string_view path, etl::span<uint8_t> output)
    {
        npos::mdlwr::dev::msg::FileHash request(path, output);
        sender.getApi().send(sender, request);
    }
}
