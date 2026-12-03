/**
 * @file TimerTask.test.cpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include "mock/FakeBus.hpp"
#include "mock/FakeSystemTick.hpp"

#include <libnpos/driver/task/Timer.hpp>

#include <CppUTest/TestHarness.h>

using npos::sys::dev::msg::Timer;

TEST_GROUP(TimerTask)
{
    mock::FakeBus bus;
    mock::FakeSystemTick tick;
    npos::driver::task::Timer::MessageQueue<1> queue;
    npos::driver::task::Timer timer{9, queue, bus, tick};

    Timer single(npos::sys::dev::Tick interval) { return Timer({ 2, 1 }, Timer::SINGLE_SHOT, interval); }
};

TEST(TimerTask, KeepsPriority)
{
    CHECK_EQUAL(9, timer.getPriority());
}

TEST(TimerTask, AcceptsOnlyTimerMessages)
{
    CHECK_TRUE(timer.accepts(npos::sys::dev::msg::Type::TIMER));
    CHECK_FALSE(timer.accepts(npos::sys::dev::msg::Type::LED));
}

TEST(TimerTask, IsNotReadyWithoutTimers)
{
    CHECK_FALSE(timer.isReady());
}

TEST(TimerTask, ReceiveIgnoresOtherMessageTypes)
{
    npos::kernel::ipc::Message message;
    message.type = npos::sys::dev::msg::Type::LED;

    timer.receiveRequest(message);

    CHECK_FALSE(timer.isReady());
    CHECK_EQUAL(1, bus.released.size());
    CHECK_EQUAL(1, bus.responded.size());
    CHECK_EQUAL(npos::kernel::ipc::Message::STATUS_MESSAGE_NOT_SUPPORTED, message.output.status);
}

TEST(TimerTask, UnknownRequestHandlerAnswersNotSupported)
{
    npos::kernel::ipc::Message message;
    message.output.status = 0;

    timer.handleUnknownRequest(message);

    CHECK_EQUAL(1, bus.responded.size());
    POINTERS_EQUAL(&message, bus.responded[0]);
    CHECK_EQUAL(npos::kernel::ipc::Message::STATUS_MESSAGE_NOT_SUPPORTED, message.output.status);
}

TEST(TimerTask, ReceivedResponsesAreReleased)
{
    npos::kernel::ipc::Message message;

    timer.receiveResponse(message);

    CHECK_FALSE(timer.isReady());
    CHECK_EQUAL(1, bus.released.size());
}

TEST(TimerTask, ReceiveSchedulesEventAndAddressesTheTarget)
{
    tick.tick = 100;
    auto request = single(20);

    timer.receiveRequest(request);

    CHECK_EQUAL(120, request.getEventTick());
    CHECK_EQUAL(2, request.recipient.portId);
    CHECK_EQUAL(1, request.recipient.serviceId);
}

TEST(TimerTask, ReceiveWhenFullAnswersNoMemoryAndReleases)
{
    auto first = single(10);
    auto second = single(10);
    timer.receiveRequest(first);

    timer.receiveRequest(second);

    CHECK_EQUAL(1, bus.responded.size());
    CHECK_EQUAL(Timer::NO_MEMORY, second.getStatus());
    CHECK_EQUAL(1, bus.released.size());
}

TEST(TimerTask, IsReadyOnceTheIntervalElapsed)
{
    auto request = single(10);
    timer.receiveRequest(request);

    CHECK_FALSE(timer.isReady());

    tick.tick = 10;

    CHECK_TRUE(timer.isReady());
}

TEST(TimerTask, ProcessBeforeEventDoesNothing)
{
    auto request = single(10);
    timer.receiveRequest(request);

    timer.process();

    CHECK_EQUAL(0, bus.responded.size());
}

TEST(TimerTask, ProcessWithoutTimersDoesNothing)
{
    timer.process();

    CHECK_EQUAL(0, bus.responded.size());
}

TEST(TimerTask, SingleShotTimerAnswersOnceAndIsReleased)
{
    auto request = single(10);
    timer.receiveRequest(request);
    tick.tick = 10;

    timer.process();

    CHECK_EQUAL(1, bus.responded.size());
    CHECK_EQUAL(Timer::SUCCESS, request.getStatus());
    CHECK_EQUAL(1, bus.released.size());
    CHECK_FALSE(timer.isReady());
}

TEST(TimerTask, RepeatingTimerIsRescheduled)
{
    Timer request({ 2, 1 }, Timer::REPEATING, 10);
    timer.receiveRequest(request);
    tick.tick = 10;

    timer.process();

    CHECK_EQUAL(1, bus.responded.size());
    CHECK_EQUAL(0, bus.released.size());
    CHECK_EQUAL(20, request.getEventTick());
}

TEST(TimerTask, CompareTimerMessageOrdersCorrectly)
{
    Timer first({ 2, 1 }, npos::sys::dev::msg::Timer::SINGLE_SHOT, 10);
    Timer second({ 2, 1 }, npos::sys::dev::msg::Timer::SINGLE_SHOT, 20);
    Timer third({ 2, 1 }, npos::sys::dev::msg::Timer::SINGLE_SHOT, 10);
    Timer fourth({ 2, 1 }, npos::sys::dev::msg::Timer::SINGLE_SHOT, 10);

    first.setEventTick(100);
    second.setEventTick(200);

    //Systick overflow situation
    third.setEventTick(0xFFFFFF00);
    fourth.setEventTick(0x000002E8);

    npos::driver::task::CompareTimerMessage compare;
    CHECK_TRUE(compare(&second, &first));
    CHECK_FALSE(compare(&first, &second));
    CHECK_TRUE(compare(&fourth, &third));
    CHECK_FALSE(compare(&third, &fourth));
}

TEST(TimerTask, IsReadyWhenSystickOverflows)
{
    tick.tick = 0xFFFFFFFF;

    Timer request({ 2, 1 }, Timer::SINGLE_SHOT, 10);
    timer.receiveRequest(request);

    CHECK_FALSE(timer.isReady());

    tick.tick = 10;

    CHECK_TRUE(timer.isReady());
}