#pragma once

/**
 * @file Touch.hpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <etl/string.h>

#include <libnpos/cli/Program.hpp>
#include <libnpos/cli/utils/Text.hpp>
#include <libnpos/sys/fs/Api.hpp>

namespace npos::cli::program
{
    class Touch : public Program
    {
    public:
        explicit Touch(Api& api);

        void start(Host& terminal, etl::string_view args) override;
        void handleResponse(kernel::ipc::Message& message) override;

    private:
        enum class State { IDLE, OPENING, CLOSING };

        void report(sys::fs::msg::Status status);

        Host* host = nullptr;
        State state = State::IDLE;
        etl::string<utils::text::MAX_PATH> path;
        int exitCode = 0;
    };
}
