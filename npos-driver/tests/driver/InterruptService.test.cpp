/**
 * @file InterruptService.test.cpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include "mock/FakeHash.hpp"
#include "mock/RecordingApi.hpp"

#include <libnpos/driver/InterruptService.hpp>
#include <libnpos/driver/service/HashProcessor.hpp>

#include <CppUTest/TestHarness.h>

namespace
{
    class Recorder : public npos::driver::InterruptService
    {
    public:
        using npos::driver::InterruptService::InterruptService;

        void handleRequest(npos::kernel::ipc::Message&) override {}
        void handleResponse(npos::kernel::ipc::Message&) override {}
        bool acceptsRequest(npos::kernel::ipc::Message::Type) const override { return false; }

        void onInterrupt(const npos::driver::hal::Interrupt& interrupt) override { codes.push_back(interrupt.code); }

        etl::vector<int, 8> codes;
    };
}

TEST_GROUP(InterruptService)
{
    mock::RecordingApi api;
    mock::FakeHash device;
    npos::driver::InterruptService::InterruptQueue<2> queue;
    Recorder service{api, queue, device};
};

TEST(InterruptService, RegistersItselfAsDeviceHandler)
{
    CHECK_TRUE(device.source.handler != nullptr);
}

TEST(InterruptService, NoInterruptIsPendingInitially)
{
    CHECK_FALSE(service.isInterruptPending());
}

TEST(InterruptService, InterruptFromDeviceBecomesPending)
{
    device.fire(npos::driver::hal::Interrupt::HASH_INT, 1);

    CHECK_TRUE(service.isInterruptPending());
}

TEST(InterruptService, PendingCheckGuardsDeviceInterrupts)
{
    service.isInterruptPending();

    CHECK_EQUAL(1, device.source.disableCount);
    CHECK_EQUAL(1, device.source.enableCount);
}

TEST(InterruptService, ProcessInterruptDeliversInOrder)
{
    device.fire(npos::driver::hal::Interrupt::HASH_INT, 1);
    device.fire(npos::driver::hal::Interrupt::HASH_INT, 2);

    service.processInterrupt();
    service.processInterrupt();

    CHECK_EQUAL(2, service.codes.size());
    CHECK_EQUAL(1, service.codes[0]);
    CHECK_EQUAL(2, service.codes[1]);
    CHECK_FALSE(service.isInterruptPending());
}

TEST(InterruptService, ProcessInterruptWithoutPendingDoesNothing)
{
    service.processInterrupt();

    CHECK_EQUAL(0, service.codes.size());
    CHECK_EQUAL(device.source.disableCount, device.source.enableCount);
}

TEST(InterruptService, InterruptsAreDroppedWhenQueueIsFull)
{
    device.fire(npos::driver::hal::Interrupt::HASH_INT, 1);
    device.fire(npos::driver::hal::Interrupt::HASH_INT, 2);
    device.fire(npos::driver::hal::Interrupt::HASH_INT, 3);

    service.processInterrupt();
    service.processInterrupt();
    service.processInterrupt();

    CHECK_EQUAL(2, service.codes.size());
}

TEST_GROUP(InterruptServiceStatic)
{
    mock::RecordingApi api;
    mock::FakeHash device;
    npos::driver::InterruptServiceStatic<npos::driver::service::HashProcessor, 4> processor{api, device, "hash"};
};

TEST(InterruptServiceStatic, OwnsTheInterruptQueueOfTheService)
{
    CHECK_TRUE(device.source.handler != nullptr);
    CHECK_FALSE(processor.isInterruptPending());

    for(int code = 0; code < 5; code++)
        device.fire(npos::driver::hal::Interrupt::HASH_INT, code);

    CHECK_TRUE(processor.isInterruptPending());

    int processed = 0;
    while(processor.isInterruptPending())
    {
        processor.processInterrupt();
        processed++;
    }

    CHECK_EQUAL(4, processed);
}
