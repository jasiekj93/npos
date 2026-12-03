#pragma once

/**
 * @file Sha256sum.hpp
 * @author Adrian Szczepanski
 * @date 19-11-2026
 */

#include <etl/span.h>
#include <etl/string.h>

#include <libnpos/mdlwr/console/utils/Command.hpp>
#include <libnpos/driver/hal/Hash.hpp>

namespace npos::mdlwr::console::program
{
    // sha256sum <file>... - print the SHA-256 digest and the name of every file, like `sha256sum` does.
    // The digest is counted by the dev::service::FileHash service.
    // The files are handled one after another, a failing one is reported and does not stop the rest.
    class Sha256sum : public utils::Command
    {
    public:
        explicit Sha256sum(Api& api);

        void resume() override;

        void handleResponse(npos::kernel::ipc::Message& message) override;

    protected:
        void begin() override;

    private:
        enum class State
        {
            IDLE,
            HASHING,
            PRINTING
        };

        void next();

        void print();

        State state = State::IDLE;
        size_t operandsLeft = 0;
        etl::string_view operand;
        Path path;
        uint8_t digest[npos::driver::hal::Hash::DIGEST_SIZE] = {};
        etl::string<2 * npos::driver::hal::Hash::DIGEST_SIZE + 2 + ARGUMENTS_SIZE + 2> line;
        size_t offset = 0;
    };
}
