/**
 * @file Api.cpp
 * @author Adrian Szczepanski
 * @date 29-09-2026
 */

#include "Api.hpp"

namespace npos::sys::fs::api
{
    using namespace kernel;

    void stat(ipc::Service& sender, etl::string_view path, Info& info)
    {
        msg::Stat request(path, info);
        sender.getApi().send(sender, request);
    }

    void rename(ipc::Service& sender, etl::string_view oldPath, etl::string_view newPath)
    {
        msg::Rename request(oldPath, newPath);
        sender.getApi().send(sender, request);
    }

    namespace file
    {
        void open(ipc::Service& sender, etl::string_view name, ipc::Message::Input::Open::Flags flags)
        {
            msg::file::Open request(name, flags);
            sender.getApi().send(sender, request);
        }

        void close(ipc::Service& sender, ipc::Oid file)
        {
            msg::file::Close request(file);
            sender.getApi().send(sender, request);
        }

        void read(ipc::Service& sender, ipc::Oid file, ipc::Message::Input::ReadWrite::Length maxLength, etl::span<uint8_t> buffer)
        {
            msg::file::Read request(file, maxLength, buffer);
            sender.getApi().send(sender, request);
        }

        void write(ipc::Service& sender, ipc::Oid file, etl::span<const uint8_t> buffer)
        {
            msg::file::Write request(file, buffer);
            sender.getApi().send(sender, request);
        }

        void remove(ipc::Service& sender, etl::string_view path)
        {
            msg::file::Remove request(path);
            sender.getApi().send(sender, request);
        }
    }

    namespace dir
    {
        void open(ipc::Service& sender, etl::string_view path)
        {
            msg::dir::Open request(path);
            sender.getApi().send(sender, request);
        }

        void close(ipc::Service& sender, ipc::Oid dir)
        {
            msg::dir::Close request(dir);
            sender.getApi().send(sender, request);
        }

        void read(ipc::Service& sender, ipc::Oid dir, Info& entry)
        {
            msg::dir::Read request(dir, entry);
            sender.getApi().send(sender, request);
        }

        void make(ipc::Service& sender, etl::string_view path)
        {
            msg::dir::Make request(path);
            sender.getApi().send(sender, request);
        }

        void remove(ipc::Service& sender, etl::string_view path)
        {
            msg::dir::Remove request(path);
            sender.getApi().send(sender, request);
        }
    }
}
