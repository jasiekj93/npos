#pragma once

/**
 * @file Transfer.hpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include <libnpos/mdlwr/console/utils/Command.hpp>
#include <libnpos/mdlwr/fs/msg/Status.hpp>
#include <libnpos/sys/fs/msg/Status.hpp>

namespace npos::mdlwr::console::utils
{
    // Base of cp and mv: `name [options] <source>... <destination>`.
    // The last operand is the destination. When it is an existing directory, every source goes into it
    // under its own name, otherwise there must be exactly one source and it becomes the destination.
    // The sources are handled one after another, a failing one is reported and does not stop the rest.
    class Transfer : public Command
    {
    public:
        void handleResponse(npos::kernel::ipc::Message& message) override;

    protected:
        Transfer(Api& api, etl::string_view name, etl::string_view description, etl::string_view usage,
            etl::string_view options, const char* action);

        // False when a directory is refused, which the program has to tell the user about itself.
        virtual bool directoriesAllowed() const = 0;

        // Sends the request moving the source to the target. Returns the type of the request, the response
        // of which finishes the transfer.
        virtual npos::kernel::ipc::Message::Type send(bool directory, etl::string_view source, etl::string_view target) = 0;

        void begin() override;

    private:
        enum class State
        {
            IDLE,
            CHECKING_DESTINATION,
            CHECKING_SOURCE,
            TRANSFERRING
        };

        void onDestinationChecked(npos::sys::fs::msg::Status status);

        void nextSource();

        void onSourceChecked(npos::sys::fs::msg::Status status);

        void onTransferred(mdlwr::fs::msg::Status status);

        // Into an existing directory the source keeps its name.
        bool makeTarget();

        void finishTransfer();

        const char* action;
        State state = State::IDLE;
        npos::kernel::ipc::Message::Type requestType = 0;
        size_t sourcesLeft = 0;
        etl::string_view sourceOperand;
        bool destinationExists = false;
        bool destinationIsDirectory = false;
        Path source;
        Path destination;
        Path target;
    };
}
