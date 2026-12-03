#pragma once

/**
 * @file Rm.hpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include <libnpos/mdlwr/console/utils/Command.hpp>
#include <libnpos/sys/fs/msg/Status.hpp>

namespace npos::mdlwr::console::program
{
    // rm [-rf] <path>... - remove files. Directories only with -r (or -R), together with everything inside.
    // With -f a missing path is not an error.
    // The paths are handled one after another, a failing one is reported and does not stop the rest.
    class Rm : public utils::Command
    {
    public:
        explicit Rm(Api& api);

        void handleResponse(npos::kernel::ipc::Message& message) override;

    protected:
        void begin() override;

    private:
        enum class State
        {
            IDLE,
            CHECKING,
            REMOVING
        };

        void next();

        void onChecked(npos::sys::fs::msg::Status status);

        void onRemoved(const char* reason, bool success);

        State state = State::IDLE;
        size_t operandsLeft = 0;
        etl::string_view operand;
        Path path;
    };
}
