#pragma once

/**
 * @file Heartbeat.hpp
 * @author Adrian Szczepanski
 * @date 19-10-2026
 */

#include <etl/string_view.h>

#include <libnpos/kernel/ipc/Service.hpp>
#include <libnpos/sys/dev/Api.hpp>

namespace npos::driver::service
{
    // Opens the led device and toggles one of its leds every interval ticks.
    class Heartbeat : public kernel::ipc::Service
    {
    public:
        Heartbeat(Api& api, etl::string_view ledName, sys::dev::msg::Led::Id ledId, sys::dev::Tick interval);

        void initialize() override;
        void handleRequest(kernel::ipc::Message&) override;
        void handleResponse(kernel::ipc::Message& message) override;
        bool acceptsRequest(kernel::ipc::Message::Type) const override;

    private:
        void onOpen(sys::dev::msg::Open& response);
        void onTimer(sys::dev::msg::Timer& response);

        etl::string_view ledName;
        sys::dev::msg::Led::Id ledId;
        sys::dev::Tick interval;
        kernel::ipc::Oid led = kernel::ipc::NULL_OID;
        bool started = false;
    };
}
