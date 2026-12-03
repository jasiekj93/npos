#pragma once

/**
 * @file RtcClock.hpp
 * @author Adrian Szczepanski
 * @date 29-09-2026
 */

#include <etl/optional.h>
#include <etl/string_view.h>
#include <etl/utility.h>

#include <libnpos/kernel/ipc/Service.hpp>
#include <libnpos/sys/dev/Api.hpp>
#include <libnpos/sys/dev/Timestamp.hpp>
#include <libnpos/sys/dev/msg/Clock.hpp>
#include <libnpos/sys/dev/msg/Open.hpp>
#include <libnpos/sys/dev/msg/Close.hpp>
#include <libnpos/driver/hal/Rtc.hpp>

namespace npos::driver::service
{
    class RtcClock : public kernel::ipc::Service
    {
    public:
        static constexpr sys::dev::Timestamp MAX_TIMESTAMP = 4102444799;
        static constexpr sys::dev::Timestamp MIN_TIMESTAMP = 946684800;

        using DateTime = etl::pair<hal::Rtc::Time, hal::Rtc::Date>;

        static sys::dev::Timestamp fromRtcTime(const hal::Rtc::Time& time, const hal::Rtc::Date& date);

        static etl::optional<DateTime> toRtcTime(sys::dev::Timestamp timestamp);

        RtcClock(Api& api, hal::Rtc& rtc, etl::string_view name);

        void handleRequest(kernel::ipc::Message& message) override;

        void handleResponse(kernel::ipc::Message& message) override;

        bool acceptsRequest(kernel::ipc::Message::Type type) const override;

    protected:
        void getTime(sys::dev::msg::Clock& request);

        void setTime(sys::dev::msg::Clock& request);

        void open(kernel::ipc::Message& message);

        void close(kernel::ipc::Message& message);

    private:
        hal::Rtc& rtc;
        kernel::ipc::Oid owner = kernel::ipc::NULL_OID;
        etl::string_view name;
    };
}
