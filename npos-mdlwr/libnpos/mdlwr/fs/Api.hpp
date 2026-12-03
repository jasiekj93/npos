#pragma once

/**
 * @file Api.hpp
 * @author Adrian Szczepanski
 * @date 19-11-2026
 */

#include <libnpos/kernel/ipc/Service.hpp>
#include <libnpos/mdlwr/fs/msg/file/Copy.hpp>
#include <libnpos/mdlwr/fs/msg/file/Move.hpp>
#include <libnpos/mdlwr/fs/msg/file/Read.hpp>
#include <libnpos/mdlwr/fs/msg/file/Write.hpp>
#include <libnpos/mdlwr/fs/msg/dir/Count.hpp>
#include <libnpos/mdlwr/fs/msg/dir/Copy.hpp>
#include <libnpos/mdlwr/fs/msg/dir/Move.hpp>
#include <libnpos/mdlwr/fs/msg/dir/Remove.hpp>

namespace npos::mdlwr::fs::api
{
    namespace file
    {
        void copy(kernel::ipc::Service& sender, etl::string_view oldPath, etl::string_view newPath);
        void move(kernel::ipc::Service& sender, etl::string_view oldPath, etl::string_view newPath);
        void read(kernel::ipc::Service& sender, etl::string_view pathToFile, etl::span<uint8_t> output);
        void write(kernel::ipc::Service& sender, etl::string_view pathToFile, etl::span<const uint8_t> input, bool append);
    }

    namespace dir
    {
        void count(kernel::ipc::Service& sender, etl::string_view path);
        void copy(kernel::ipc::Service& sender, etl::string_view oldPath, etl::string_view newPath);
        void move(kernel::ipc::Service& sender, etl::string_view oldPath, etl::string_view newPath);
        void remove(kernel::ipc::Service& sender, etl::string_view path);
    }
}
