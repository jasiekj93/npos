#pragma once

/**
 * @file Api.hpp
 * @author Adrian Szczepanski
 * @date 29-09-2026
 */

#include <etl/span.h>
#include <etl/string_view.h>

#include <libnpos/kernel/ipc/Service.hpp>
#include <libnpos/sys/fs/Info.hpp>
#include <libnpos/sys/fs/msg/Stat.hpp>
#include <libnpos/sys/fs/msg/Rename.hpp>
#include <libnpos/sys/fs/msg/file/Open.hpp>
#include <libnpos/sys/fs/msg/file/Close.hpp>
#include <libnpos/sys/fs/msg/file/Read.hpp>
#include <libnpos/sys/fs/msg/file/Write.hpp>
#include <libnpos/sys/fs/msg/file/Remove.hpp>
#include <libnpos/sys/fs/msg/dir/Open.hpp>
#include <libnpos/sys/fs/msg/dir/Close.hpp>
#include <libnpos/sys/fs/msg/dir/Read.hpp>
#include <libnpos/sys/fs/msg/dir/Make.hpp>
#include <libnpos/sys/fs/msg/dir/Remove.hpp>

namespace npos::sys::fs::api
{
    void stat(kernel::ipc::Service& sender, etl::string_view path, Info& info);
    void rename(kernel::ipc::Service& sender, etl::string_view oldPath, etl::string_view newPath);

    namespace file
    {
        void open(kernel::ipc::Service& sender, etl::string_view name, kernel::ipc::Message::Input::Open::Flags flags);
        void close(kernel::ipc::Service& sender, kernel::ipc::Oid file);
        void read(kernel::ipc::Service& sender, kernel::ipc::Oid file, kernel::ipc::Message::Input::ReadWrite::Length maxLength, etl::span<uint8_t> buffer);
        void write(kernel::ipc::Service& sender, kernel::ipc::Oid file, etl::span<const uint8_t> buffer);
        void remove(kernel::ipc::Service& sender, etl::string_view path);
    }

    namespace dir
    {
        void open(kernel::ipc::Service& sender, etl::string_view path);
        void close(kernel::ipc::Service& sender, kernel::ipc::Oid dir);
        void read(kernel::ipc::Service& sender, kernel::ipc::Oid dir, Info& entry);
        void make(kernel::ipc::Service& sender, etl::string_view path);
        void remove(kernel::ipc::Service& sender, etl::string_view path);
    }
}
