#pragma once

/**
 * @file ProgramHarness.hpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <cstring>

#include <libnpos/sys/fs/Api.hpp>

#include "FakeHost.hpp"
#include "RecordingApi.hpp"

namespace mock
{
    // Plays the filesystem side for a program: takes its requests from the api and answers them.
    class ProgramHarness
    {
    public:
        explicit ProgramHarness(npos::console::Program& program, RecordingApi& api)
            : program(program)
            , api(api)
        {
        }

        bool hasRequest() const { return not api.sent.empty(); }

        // Pops the oldest request the program sent.
        npos::kernel::ipc::Message take()
        {
            auto message = api.sent.front();
            api.sent.erase(api.sent.begin());
            return message;
        }

        npos::kernel::ipc::Message::Type nextType() const { return api.sent.front().type; }

        void answerOpen(npos::sys::fs::msg::Status status, npos::kernel::ipc::Oid opened = { 5, 0 })
        {
            auto message = take();
            auto& response = reinterpret_cast<npos::sys::fs::msg::file::Open&>(message);
            response.setStatus(status).setOpened(opened);
            program.handleResponse(message);
        }

        void answerDirOpen(npos::sys::fs::msg::Status status, npos::kernel::ipc::Oid opened = { 5, 0 })
        {
            auto message = take();
            auto& response = reinterpret_cast<npos::sys::fs::msg::dir::Open&>(message);
            response.setStatus(status).setOpened(opened);
            program.handleResponse(message);
        }

        void answerClose(npos::sys::fs::msg::Status status = npos::sys::fs::msg::Status::SUCCESS)
        {
            auto message = take();
            auto& response = reinterpret_cast<npos::sys::fs::msg::file::Close&>(message);
            response.setStatus(status);
            program.handleResponse(message);
        }

        void answerDirClose(npos::sys::fs::msg::Status status = npos::sys::fs::msg::Status::SUCCESS)
        {
            auto message = take();
            auto& response = reinterpret_cast<npos::sys::fs::msg::dir::Close&>(message);
            response.setStatus(status);
            program.handleResponse(message);
        }

        void answerRead(const char* data, npos::sys::fs::msg::Status status = npos::sys::fs::msg::Status::SUCCESS)
        {
            auto message = take();
            auto& response = reinterpret_cast<npos::sys::fs::msg::file::Read&>(message);
            auto length = std::strlen(data);
            std::memcpy(message.output.data, data, length);
            response.setOutputLength(length).setStatus(status);
            program.handleResponse(message);
        }

        void answerWrite(npos::sys::fs::msg::Status status = npos::sys::fs::msg::Status::SUCCESS)
        {
            auto message = take();
            auto& response = reinterpret_cast<npos::sys::fs::msg::file::Write&>(message);
            response.setOutputLength(message.input.size).setStatus(status);
            program.handleResponse(message);
        }

        void answerDirRead(npos::sys::fs::msg::Status status, npos::sys::fs::Info::Type type = npos::sys::fs::Info::FILE,
            uint32_t size = 0, const char* name = "")
        {
            auto message = take();
            auto& response = reinterpret_cast<npos::sys::fs::msg::dir::Read&>(message);
            auto& entry = response.getEntry();
            entry.type = type;
            entry.size = size;
            std::strncpy(entry.name, name, sizeof(entry.name) - 1);
            response.setStatus(status);
            program.handleResponse(message);
        }

        npos::console::Program& program;
        RecordingApi& api;
    };
}
