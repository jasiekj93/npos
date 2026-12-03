/**
 * @file ApiFs.cpp
 * @author Adrian Szczepanski
 * @date 19-11-2026
 */

#include "Api.hpp"

namespace npos::mdlwr::fs::api
{
    namespace file
    {
        void copy(kernel::ipc::Service& sender, etl::string_view oldPath, etl::string_view newPath)
        {
            npos::mdlwr::fs::msg::file::Copy request(oldPath, newPath);
            sender.getApi().send(sender, request);
        }

        void move(kernel::ipc::Service& sender, etl::string_view oldPath, etl::string_view newPath)
        {
            npos::mdlwr::fs::msg::file::Move request(oldPath, newPath);
            sender.getApi().send(sender, request);
        }

        void read(kernel::ipc::Service& sender, etl::string_view pathToFile, etl::span<uint8_t> output)
        {
            npos::mdlwr::fs::msg::file::Read request(pathToFile, output);
            sender.getApi().send(sender, request);
        }

        void write(kernel::ipc::Service& sender, etl::string_view pathToFile, etl::span<const uint8_t> input, bool append)
        {
            npos::mdlwr::fs::msg::file::Write request(pathToFile, input, append);
            sender.getApi().send(sender, request);
        }
    }

    namespace dir
    {
        void count(kernel::ipc::Service& sender, etl::string_view path)
        {
            npos::mdlwr::fs::msg::dir::Count request(path);
            sender.getApi().send(sender, request);
        }

        void copy(kernel::ipc::Service& sender, etl::string_view oldPath, etl::string_view newPath)
        {
            npos::mdlwr::fs::msg::dir::Copy request(oldPath, newPath);
            sender.getApi().send(sender, request);
        }

        void move(kernel::ipc::Service& sender, etl::string_view oldPath, etl::string_view newPath)
        {
            npos::mdlwr::fs::msg::dir::Move request(oldPath, newPath);
            sender.getApi().send(sender, request);
        }

        void remove(kernel::ipc::Service& sender, etl::string_view path)
        {
            npos::mdlwr::fs::msg::dir::Remove request(path);
            sender.getApi().send(sender, request);
        }
    }
}
