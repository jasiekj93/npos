/**
 * @file HashProcessor.test.cpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include "mock/FakeHash.hpp"
#include "mock/RecordingApi.hpp"

#include <libnpos/driver/service/HashProcessor.hpp>

#include <CppUTest/TestHarness.h>

using npos::sys::dev::msg::Hash;
using npos::driver::hal::Interrupt;

TEST_GROUP(HashProcessor)
{
    mock::RecordingApi api;
    mock::FakeHash hash;
    npos::driver::InterruptService::InterruptQueue<4> queue;
    npos::driver::service::HashProcessor processor{api, queue, hash, "hash"};
    uint8_t input[16] = {};
    uint8_t digest[npos::driver::hal::Hash::DIGEST_SIZE];
    npos::kernel::ipc::Oid owner;

    void setup() override 
    { 
        processor.setId(2);
        owner = { 3, 2 };
    }

    void open()
    {
        npos::sys::dev::msg::Open request("hash");
        request.sender = owner;
        processor.handleRequest(request);
        api.responded.clear();
    }

    void interrupt(npos::driver::hal::Interrupt::Code code, Interrupt::Type type = Interrupt::HASH_INT)
    {
        hash.fire(type, code);
        processor.processInterrupt();
    }

    Hash accumulate(npos::kernel::ipc::Oid sender = {0, 0}) 
    { 
        if(sender.portId == 0 && sender.serviceId == 0)
            sender = owner;
        auto msg = Hash(sender, Hash::ACCUMULATE, etl::span<const uint8_t>(input, sizeof(input)));
        msg.sender = sender;
        return msg;
    }
    
    uint8_t statusOfResponse() { return api.responded[0].output.status; }
};

TEST(HashProcessor, UnsupportedOperationIsAnsweredWithNotSupported)
{
    open();
    auto request = accumulate();
    request.input.readWrite.mode = 99;

    processor.handleRequest(request);

    CHECK_EQUAL(1, api.responded.size());
    CHECK_EQUAL(npos::kernel::ipc::Message::STATUS_MESSAGE_NOT_SUPPORTED, statusOfResponse());
}

TEST(HashProcessor, AccumulateThatCannotStartIsAnsweredAndDoesNotBlockTheDevice)
{
    open();
    hash.failAccumulate = true;
    auto failed = accumulate();

    processor.handleRequest(failed);

    CHECK_EQUAL(1, api.responded.size());
    CHECK_EQUAL(Hash::DEVICE_FAILURE, statusOfResponse());

    api.responded.clear();
    hash.failAccumulate = false;
    auto next = accumulate();
    processor.handleRequest(next);

    CHECK_EQUAL(0, api.responded.size());
}

TEST(HashProcessor, AccumulateEndThatCannotStartIsAnswered)
{
    open();
    hash.failAccumulate = true;
    Hash request(owner, Hash::ACCUMULATE_END, etl::span<const uint8_t>(input, sizeof(input)), etl::span<uint8_t>(digest, sizeof(digest)));
    request.sender = owner;

    processor.handleRequest(request);

    CHECK_EQUAL(1, api.responded.size());
    CHECK_EQUAL(Hash::DEVICE_FAILURE, statusOfResponse());
}

TEST(HashProcessor, AcceptsHashAndOpenMessages)
{
    CHECK_TRUE(processor.acceptsRequest(npos::sys::dev::msg::Type::HASH));
    CHECK_TRUE(processor.acceptsRequest(npos::sys::dev::msg::Type::OPEN));
    CHECK_FALSE(processor.acceptsRequest(npos::sys::dev::msg::Type::LED));
}

TEST(HashProcessor, OpenInitializesHashOnceAndAnswersWithOid)
{
    npos::sys::dev::msg::Open request("hash");
    request.sender = owner;

    processor.handleRequest(request);
    processor.handleRequest(request);

    CHECK_EQUAL(1, hash.initCount);
    CHECK_EQUAL(2, api.responded.size());
    CHECK_EQUAL(npos::sys::dev::msg::Open::SUCCESS, statusOfResponse());
    CHECK_EQUAL(2, api.responded[0].output.open.opened.serviceId);
}

TEST(HashProcessor, OpenWithOtherNameIsIgnored)
{
    npos::sys::dev::msg::Open request("other");

    processor.handleRequest(request);

    CHECK_EQUAL(0, api.responded.size());
}

TEST(HashProcessor, OpenReportsInitFailure)
{
    hash.failInit = true;
    npos::sys::dev::msg::Open request("hash");
    request.sender = owner;

    processor.handleRequest(request);

    CHECK_EQUAL(npos::sys::dev::msg::Open::INIT_FAILURE, statusOfResponse());
}

TEST(HashProcessor, RequestBeforeOpenIsRejected)
{
    auto request = accumulate();

    processor.handleRequest(request);

    CHECK_EQUAL(Hash::NOT_INITIALIZED, statusOfResponse());
}

TEST(HashProcessor, AccumulateStartsHardwareAndHoldsRequestUntilInterrupt)
{
    open();
    auto request = accumulate();

    processor.handleRequest(request);

    CHECK_EQUAL(sizeof(input), hash.accumulated);
    CHECK_EQUAL(0, api.responded.size());
}

TEST(HashProcessor, InputCompleteAnswersSuccessAndReleasesRequest)
{
    open();
    auto request = accumulate();
    processor.handleRequest(request);

    interrupt(npos::driver::hal::Hash::INPUT_COMPLETE);

    CHECK_EQUAL(1, api.responded.size());
    CHECK_EQUAL(Hash::SUCCESS, statusOfResponse());
}

TEST(HashProcessor, SecondRequestWhileBusyIsRejected)
{
    open();
    auto first = accumulate();
    auto second = accumulate();
    processor.handleRequest(first);

    processor.handleRequest(second);

    CHECK_EQUAL(1, api.responded.size());
    CHECK_EQUAL(Hash::BUSY, statusOfResponse());
}

TEST(HashProcessor, AccumulateEndWithWrongOutputSizeIsRejected)
{
    open();
    Hash request(owner, Hash::ACCUMULATE_END, etl::span<const uint8_t>(input, sizeof(input)), etl::span<uint8_t>(digest, 4));
    request.sender = owner;

    processor.handleRequest(request);

    CHECK_EQUAL(Hash::INVALID_OUTPUT_SIZE, statusOfResponse());
}

TEST(HashProcessor, AccumulateEndFinishesWithDigestInterrupt)
{
    open();
    Hash request(owner, Hash::ACCUMULATE_END, etl::span<const uint8_t>(input, sizeof(input)), etl::span<uint8_t>(digest, sizeof(digest)));
    request.sender = owner;

    processor.handleRequest(request);
    interrupt(npos::driver::hal::Hash::DIGEST_COMPLETE);

    CHECK_EQUAL(sizeof(digest), hash.digestSize);
    CHECK_EQUAL(Hash::SUCCESS, statusOfResponse());
}

TEST(HashProcessor, ErrorInterruptReportsDeviceFailure)
{
    open();
    auto request = accumulate();
    processor.handleRequest(request);

    interrupt(npos::driver::hal::Hash::ERROR);

    CHECK_EQUAL(Hash::DEVICE_FAILURE, statusOfResponse());
    CHECK_EQUAL(0, request.referenceCount);
}

TEST(HashProcessor, InterruptWithoutRequestIsIgnored)
{
    open();

    interrupt(npos::driver::hal::Hash::INPUT_COMPLETE);

    CHECK_EQUAL(0, api.responded.size());
}

TEST(HashProcessor, InterruptFromOtherPeripheralIsIgnored)
{
    open();
    auto request = accumulate();
    processor.handleRequest(request);

    interrupt(npos::driver::hal::Hash::INPUT_COMPLETE, Interrupt::UART);

    CHECK_EQUAL(0, api.responded.size());
}

TEST(HashProcessor, UnknownEventKeepsRequestPending)
{
    open();
    auto request = accumulate();
    processor.handleRequest(request);

    interrupt(0x7F);

    CHECK_EQUAL(0, api.responded.size());
}

TEST(HashProcessor, CanServeNextRequestAfterCompletion)
{
    open();
    auto first = accumulate();
    processor.handleRequest(first);
    interrupt(npos::driver::hal::Hash::INPUT_COMPLETE);
    api.responded.clear();
    auto second = accumulate();

    processor.handleRequest(second);
    interrupt(npos::driver::hal::Hash::INPUT_COMPLETE);

    CHECK_EQUAL(Hash::SUCCESS, statusOfResponse());
}

TEST(HashProcessor, RejectsOpenFromDifferentOwnerWhenLocked)
{
    open();
    
    npos::sys::dev::msg::Open request("hash");
    request.sender = { 3, 1 };  // different owner
    
    processor.handleRequest(request);
    
    CHECK_EQUAL(npos::sys::dev::msg::Open::LOCKED, statusOfResponse());
}

TEST(HashProcessor, RejectsTransferFromDifferentOwner)
{
    open();
    
    auto request = accumulate({ 3, 1 });  // different owner
    
    processor.handleRequest(request);
    
    CHECK_EQUAL(Hash::LOCKED, statusOfResponse());
}
