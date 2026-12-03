/**
 * @file InterruptServiceTask.test.cpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include "mock/FakeBus.hpp"
#include "mock/FakeHash.hpp"

#include <libnpos/driver/InterruptServiceTask.hpp>

#include <CppUTest/TestHarness.h>

namespace
{
    class Recorder : public npos::driver::InterruptService
    {
    public:
        using npos::driver::InterruptService::InterruptService;

        void handleRequest(npos::kernel::ipc::Message&) override { handled++; }
        void handleResponse(npos::kernel::ipc::Message&) override { responses++; }
        bool acceptsRequest(npos::kernel::ipc::Message::Type type) const override { return type == 0x1000; }
        void onInterrupt(const npos::driver::hal::Interrupt&) override { interrupts++; }

        int handled = 0;
        int responses = 0;
        int interrupts = 0;
    };
}

TEST_GROUP(InterruptServiceTask)
{
    mock::FakeBus bus;
    mock::FakeHash device;
    npos::driver::InterruptService::InterruptQueue<4> interruptQueue;
    npos::driver::InterruptServiceTask::InterruptServiceList<2> services;
    npos::driver::InterruptServiceTask::RequestQueue<4> requests;
    npos::driver::InterruptServiceTask::ResponseQueue<4> responses;
    npos::driver::InterruptServiceTask task{5, services, requests, responses, bus};
    Recorder service{task, interruptQueue, device};

    void setup() override
    {
        task.setId(1);
        task.subscribe(service);
    }
};

TEST(InterruptServiceTask, IsNotReadyWithoutWork)
{
    CHECK_FALSE(task.isReady());
}

TEST(InterruptServiceTask, IsReadyWhenServiceHasPendingInterrupt)
{
    device.fire(npos::driver::hal::Interrupt::HASH_INT, 0);

    CHECK_TRUE(task.isReady());
}

TEST(InterruptServiceTask, IsReadyWhenMessageIsQueued)
{
    npos::kernel::ipc::Message message;
    task.receiveRequest(message);

    CHECK_TRUE(task.isReady());
}

TEST(InterruptServiceTask, ProcessHandlesInterruptBeforeMessages)
{
    npos::kernel::ipc::Message message;
    message.type = 0x1000;
    task.receiveRequest(message);
    device.fire(npos::driver::hal::Interrupt::HASH_INT, 0);

    task.process();

    CHECK_EQUAL(1, service.interrupts);
    CHECK_EQUAL(0, service.handled);
    CHECK_TRUE(task.isReady());

    task.process();

    CHECK_EQUAL(1, service.handled);
}

TEST(InterruptServiceTask, AcceptsWhatItsServicesAccept)
{
    CHECK_TRUE(task.accepts(0x1000));
    CHECK_FALSE(task.accepts(0x2000));
}
