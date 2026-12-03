/**
 * @file Timer.test.cpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <libnpos/sys/dev/msg/Timer.hpp>

#include <CppUTest/TestHarness.h>

TEST_GROUP(Timer)
{
};

TEST(Timer, StoresModeIntervalAndTarget)
{
    npos::sys::dev::msg::Timer request({ 2, 3 }, npos::sys::dev::msg::Timer::REPEATING, 1000);

    CHECK_EQUAL(npos::sys::dev::msg::Type::TIMER, request.type);
    CHECK_EQUAL(npos::sys::dev::msg::Timer::REPEATING, request.getMode());
    CHECK_EQUAL(1000, request.getInterval());
    CHECK_EQUAL(2, request.getTarget().portId);
    CHECK_EQUAL(3, request.getTarget().serviceId);
}

TEST(Timer, ResponseCarriesStatusAndEventTick)
{
    npos::sys::dev::msg::Timer request({ 2, 3 }, npos::sys::dev::msg::Timer::SINGLE_SHOT, 10);

    request.setStatus(npos::sys::dev::msg::Timer::NO_MEMORY).setEventTick(55);

    CHECK_EQUAL(npos::sys::dev::msg::Timer::NO_MEMORY, request.getStatus());
    CHECK_EQUAL(55, request.getEventTick());
}
