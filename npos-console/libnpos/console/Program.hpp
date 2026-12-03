#pragma once

/**
 * @file Program.hpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <cstddef>

#include <etl/string_view.h>

#include <libnpos/kernel/ipc/Service.hpp>

namespace npos::console
{
    // A program is a service subscribed to the terminal's task, so it receives the responses to its own requests.
    class Program : public kernel::ipc::Service
    {
    public:
        class Host
        {
        public:
            virtual ~Host() = default;

            // Returns the number of characters accepted; the rest must be sent again after resume().
            virtual size_t print(etl::string_view text) = 0;
            virtual void exit(Program& program, int code) = 0;

            virtual etl::string_view getWorkingDirectory() const = 0;
            // Path must be absolute and normalized, see utils::text::resolve().
            virtual bool setWorkingDirectory(etl::string_view path) = 0;
        };

        Program(Api& api, etl::string_view name, etl::string_view description)
            : kernel::ipc::Service(api)
            , name(name)
            , description(description)
        {
        }

        // Args stay valid only during the call.
        virtual void start(Host& host, etl::string_view args) = 0;

        // Called when the terminal output has been drained.
        virtual void resume() {}

        // Programs on default only consumes content
        virtual bool acceptsRequest(kernel::ipc::Message::Type) const override { return false; }
        virtual void handleRequest(kernel::ipc::Message&) override {}

        inline etl::string_view getName() const { return name; }
        inline etl::string_view getDescription() const { return description; }

    private:
        etl::string_view name;
        etl::string_view description;
    };
}
