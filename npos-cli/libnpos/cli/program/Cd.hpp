#pragma once

/**
 * @file Cd.hpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <etl/string.h>

#include <libnpos/cli/Program.hpp>
#include <libnpos/cli/utils/Text.hpp>
#include <libnpos/sys/fs/Api.hpp>

namespace npos::cli::program
{
    // The directory is opened first so a nonexistent path never becomes the working directory.
    class Cd : public Program
    {
    public:
        explicit Cd(Api& api);

        void start(Host& terminal, etl::string_view args) override;
        void handleResponse(kernel::ipc::Message& message) override;

    private:
        enum class State { IDLE, OPENING, CLOSING };

        Host* host = nullptr;
        State state = State::IDLE;
        etl::string<utils::text::MAX_PATH> path;
        int exitCode = 0;
    };
}
