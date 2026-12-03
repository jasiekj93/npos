#pragma once

/**
 * @file Cat.hpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <etl/span.h>
#include <etl/string.h>

#include <libnpos/console/Program.hpp>
#include <libnpos/console/utils/Text.hpp>
#include <libnpos/sys/fs/Api.hpp>

namespace npos::console::program
{
    class Cat : public Program
    {
    public:
        explicit Cat(Api& api);

        void start(Host& terminal, etl::string_view args) override;
        void resume() override;
        void handleResponse(kernel::ipc::Message& message) override;

    private:
        enum class State { IDLE, OPENING, READING, CLOSING };

        void onOpen(sys::fs::msg::file::Open& response);
        void onRead(sys::fs::msg::file::Read& response);
        void onClose();
        void print();
        void readNext();
        void close();
        // Used when the file could not be opened, so there is nothing to close.
        void finish(sys::fs::msg::Status status);
        void report(sys::fs::msg::Status status);

        Host* host = nullptr;
        State state = State::IDLE;
        etl::string<utils::text::MAX_PATH> path;
        kernel::ipc::Oid file = kernel::ipc::NULL_OID;
        uint8_t buffer[64];
        size_t offset = 0;
        size_t length = 0;
        bool waiting = false;
        int exitCode = 0;
    };
}
