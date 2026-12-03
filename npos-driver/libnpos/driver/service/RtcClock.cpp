/**
 * @file RtcClock.cpp
 * @author Adrian Szczepanski
 * @date 29-09-2026
 */

#include "RtcClock.hpp"

using namespace npos;
using namespace npos::driver::service;

sys::dev::Timestamp RtcClock::fromRtcTime(const hal::Rtc::Time& time, const hal::Rtc::Date& date)
{
    int32_t year = 2000 + date.year;
    uint32_t month = date.month;
    uint32_t day = date.day;

    year -= (month <= 2);

    const int32_t era =
        (year >= 0 ? year : year - 399) / 400;

    const uint32_t yearOfEra =
        static_cast<uint32_t>(year - era * 400);

    const uint32_t monthPrime =
        month + (month > 2 ? -3 : 9);

    const uint32_t dayOfYear =
        (153 * monthPrime + 2) / 5 + day - 1;

    const uint32_t dayOfEra =
        yearOfEra * 365
        + yearOfEra / 4
        - yearOfEra / 100
        + dayOfYear;

    auto days = era * 146097
        + static_cast<int64_t>(dayOfEra)
        - 719468;

    return days * 86400 + time.hours * 3600 + time.minutes * 60 + time.seconds;
}

etl::optional<RtcClock::DateTime> RtcClock::toRtcTime(sys::dev::Timestamp timestamp)
{
    if(timestamp < MIN_TIMESTAMP or timestamp > MAX_TIMESTAMP)
        return etl::nullopt;

    int64_t days = timestamp / 86400;
    int64_t secondsOfDay = timestamp % 86400;

    if (secondsOfDay < 0)
    {
        secondsOfDay += 86400;
        --days;
    }

    // Howard Hinnant: civil_from_days

    days += 719468;

    const int64_t era =
        (days >= 0 ? days : days - 146096) / 146097;

    const uint32_t dayOfEra =
        static_cast<uint32_t>(days - era * 146097);

    const uint32_t yearOfEra =
        (dayOfEra
        - dayOfEra / 1460
        + dayOfEra / 36524
        - dayOfEra / 146096)
        / 365;

    int32_t year =
        static_cast<int32_t>(yearOfEra + era * 400);

    const uint32_t dayOfYear =
        dayOfEra
        - (365 * yearOfEra
        + yearOfEra / 4
        - yearOfEra / 100);

    const uint32_t monthPrime =
        (5 * dayOfYear + 2) / 153;

    const uint32_t day =
        dayOfYear
        - (153 * monthPrime + 2) / 5
        + 1;

    const uint32_t month =
        monthPrime + (monthPrime < 10 ? 3 : -9);

    year += (month <= 2);

    hal::Rtc::Time time;
    hal::Rtc::Date date;

    date.year = year - 2000;
    date.month = static_cast<uint8_t>(month);
    date.day = static_cast<uint8_t>(day);
    time.hours = static_cast<uint8_t>(secondsOfDay / 3600);
    time.minutes = static_cast<uint8_t>((secondsOfDay % 3600) / 60);
    time.seconds = static_cast<uint8_t>(secondsOfDay % 60);

    return DateTime{ time, date };
}

RtcClock::RtcClock(Api& api, hal::Rtc& rtc, etl::string_view name)
    : kernel::ipc::Service(api)
    , rtc(rtc)
    , owner(kernel::ipc::NULL_OID)
    , name(name)
{
}

void RtcClock::handleRequest(kernel::ipc::Message& message)
{
    if(message.type == sys::dev::msg::Type::CLOCK)
    {
        auto& request = static_cast<sys::dev::msg::Clock&>(message);

        if(request.getOperation() == sys::dev::msg::Clock::Operation::GET_TIME)
            return getTime(request);
        else if(request.getOperation() == sys::dev::msg::Clock::Operation::SET_TIME)
            return setTime(request);
        else
            return handleUnknownRequest(message);
    }
    else if(message.type == sys::dev::msg::Type::OPEN)
        return open(message);
    else if(message.type == sys::dev::msg::Type::CLOSE)
        return close(message);
}

void RtcClock::handleResponse(kernel::ipc::Message& message)
{
}

bool RtcClock::acceptsRequest(kernel::ipc::Message::Type type) const
{
    return (type == sys::dev::msg::Type::CLOCK or 
            type == sys::dev::msg::Type::OPEN or
            type == sys::dev::msg::Type::CLOSE);
}

void RtcClock::getTime(sys::dev::msg::Clock& request)
{
    if(owner == kernel::ipc::NULL_OID)
        return api.respond(request.setStatus(sys::dev::msg::Clock::Status::NOT_INITIALIZED));

    if(owner != request.sender)
        return api.respond(request.setStatus(sys::dev::msg::Clock::Status::LOCKED));

    hal::Rtc::Time time;
    hal::Rtc::Date date;

    if (not rtc.getTime(time))
        return api.respond(request.setStatus(sys::dev::msg::Clock::Status::DEVICE_FAILURE));

    if (not rtc.getDate(date))
        return api.respond(request.setStatus(sys::dev::msg::Clock::Status::DEVICE_FAILURE));

    return api.respond(request.setStatus(sys::dev::msg::Clock::Status::SUCCESS).setOutputTimestamp(fromRtcTime(time, date)));
}

void RtcClock::setTime(sys::dev::msg::Clock& request)
{
    if(owner == kernel::ipc::NULL_OID)
        return api.respond(request.setStatus(sys::dev::msg::Clock::Status::NOT_INITIALIZED));

    if(owner != request.sender)
        return api.respond(request.setStatus(sys::dev::msg::Clock::Status::LOCKED));

    auto result = toRtcTime(request.getInputTimestamp());

    if(not result.has_value())
        return api.respond(request.setStatus(sys::dev::msg::Clock::Status::INVALID_TIMESTAMP));

    auto [time, date] = result.value();
    
    if(not rtc.setTime(time))
        return api.respond(request.setStatus(sys::dev::msg::Clock::Status::DEVICE_FAILURE));

    if(not rtc.setDate(date))
        return api.respond(request.setStatus(sys::dev::msg::Clock::Status::DEVICE_FAILURE));
    
    return api.respond(request.setStatus(sys::dev::msg::Clock::Status::SUCCESS).setOutputTimestamp(request.getInputTimestamp()));
}

void RtcClock::open(kernel::ipc::Message& message)
{
    auto& request = static_cast<sys::dev::msg::Open&>(message);

    if(request.getName() != name)
        return;

    if(owner == request.sender)
        return api.respond(request.setStatus(sys::dev::msg::Open::Status::ALREADY_OPENED));

    if(owner != kernel::ipc::NULL_OID)
        return api.respond(request.setStatus(sys::dev::msg::Open::Status::LOCKED));

    auto status = sys::dev::msg::Open::Status::SUCCESS;

    if(not rtc.initialize())
        status = sys::dev::msg::Open::Status::INIT_FAILURE;
    else
        owner = request.sender;

    api.respond(request.setStatus(status).setOpened(getOid()));
}

void RtcClock::close(kernel::ipc::Message& message)
{
    auto& request = static_cast<sys::dev::msg::Close&>(message);

    if(owner == kernel::ipc::NULL_OID)
        return api.respond(request.setStatus(sys::dev::msg::Close::Status::NOT_INITIALIZED));

    if(owner != message.sender)
        return api.respond(request.setStatus(sys::dev::msg::Close::Status::LOCKED));

    owner = kernel::ipc::NULL_OID;
    api.respond(request.setStatus(sys::dev::msg::Close::Status::SUCCESS));
}
