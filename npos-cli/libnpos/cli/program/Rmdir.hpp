#pragma once

/**
 * @file Rmdir.hpp
 * @author Adrian Szczepanski
 * @date 30-10-2026
 */

#include <etl/string.h>

#include <libnpos/cli/Program.hpp>
#include <libnpos/cli/utils/Text.hpp>
#include <libnpos/sys/fs/Api.hpp>

namespace npos::cli::program
{
    // rmdir <path> - remove an empty directory.
    class Rmdir : public npos::cli::Program
    {
    public:
        explicit Rmdir(Api& api);

        void start(Host& terminal, etl::string_view args) override;
        void handleResponse(kernel::ipc::Message& message) override;

    private:
        Host* host = nullptr;
        bool waiting = false;
        etl::string<npos::cli::utils::text::MAX_PATH> path;
    };
}
