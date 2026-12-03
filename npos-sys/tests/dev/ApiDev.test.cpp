/**
 * @file Api.test.cpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include "mock/RecordingApi.hpp"

#include <libnpos/sys/dev/Api.hpp>

#include <CppUTest/TestHarness.h>

namespace
{
    class Sender : public npos::kernel::ipc::Service
    {
    public:
        using npos::kernel::ipc::Service::Service;
        void handleRequest(npos::kernel::ipc::Message&) override {}
        void handleResponse(npos::kernel::ipc::Message&) override {}
        bool acceptsRequest(npos::kernel::ipc::Message::Type) const override { return false; }
    };
}

TEST_GROUP(DevApi)
{
    mock::RecordingApi api;
    Sender sender{api};
    uint8_t buffer[32];
    npos::kernel::ipc::Oid device = { 1, 2 };

    const npos::kernel::ipc::Message& sent() { return api.sent[0]; }

    void setup() override { sender.setId(4); }
};

TEST(DevApi, OpenBroadcastsDeviceName)
{
    npos::sys::dev::api::open(sender, "uart0");

    CHECK_EQUAL(1, api.sent.size());
    CHECK_EQUAL(npos::sys::dev::msg::Type::OPEN, sent().type);
    CHECK_EQUAL(npos::kernel::ipc::NULL_PORT, sent().recipient.portId);
}

TEST(DevApi, CloseSendsCloseRequestToDevice)
{
    npos::sys::dev::api::close(sender, device);

    CHECK_EQUAL(npos::sys::dev::msg::Type::CLOSE, sent().type);
    CHECK_EQUAL(1, sent().recipient.portId);
    CHECK_EQUAL(2, sent().recipient.serviceId);
}

TEST(DevApi, GetTimeSendsClockRequest)
{
    npos::sys::dev::api::getTime(sender, device);

    CHECK_EQUAL(npos::sys::dev::msg::Type::CLOCK, sent().type);
    CHECK_EQUAL(npos::sys::dev::msg::Clock::GET_TIME, sent().input.attributes.mode);
}

TEST(DevApi, SetTimeSendsClockRequestWithTimestamp)
{
    npos::sys::dev::api::setTime(sender, device, 1234);

    CHECK_EQUAL(npos::sys::dev::msg::Clock::SET_TIME, sent().input.attributes.mode);
    CHECK_EQUAL(1234, sent().input.attributes.value);
}

TEST(DevApi, LedOnOffToggleSendLedRequests)
{
    npos::sys::dev::api::ledOn(sender, device, 1);
    npos::sys::dev::api::ledOff(sender, device, 2);
    npos::sys::dev::api::ledToggle(sender, device, 3);

    CHECK_EQUAL(3, api.sent.size());
    CHECK_EQUAL(npos::sys::dev::msg::Led::ON, api.sent[0].input.attributes.mode);
    CHECK_EQUAL(npos::sys::dev::msg::Led::OFF, api.sent[1].input.attributes.mode);
    CHECK_EQUAL(npos::sys::dev::msg::Led::TOGGLE, api.sent[2].input.attributes.mode);
    CHECK_EQUAL(3, api.sent[2].input.attributes.value);
}

TEST(DevApi, HashComputeSendsInputAndOutput)
{
    npos::sys::dev::api::hashCompute(sender, device, etl::span<const uint8_t>(buffer, 10), etl::span<uint8_t>(buffer, 32));

    CHECK_EQUAL(npos::sys::dev::msg::Type::HASH, sent().type);
    CHECK_EQUAL(npos::sys::dev::msg::Hash::COMPUTE, sent().input.attributes.mode);
    CHECK_EQUAL(10, sent().input.size);
    CHECK_EQUAL(32, sent().output.size);
}

TEST(DevApi, HashAccumulateSendsInput)
{
    npos::sys::dev::api::hashAccumulate(sender, device, etl::span<const uint8_t>(buffer, 10));

    CHECK_EQUAL(npos::sys::dev::msg::Type::HASH, sent().type);
    CHECK_EQUAL(10, sent().input.size);
}

TEST(DevApi, HashAccumulateEndSendsInputAndOutput)
{
    npos::sys::dev::api::hashAccumulateEnd(sender, device, etl::span<const uint8_t>(buffer, 10), etl::span<uint8_t>(buffer, 32));

    CHECK_EQUAL(npos::sys::dev::msg::Hash::ACCUMULATE_END, sent().input.readWrite.mode);
    CHECK_EQUAL(32, sent().output.size);
}

TEST(DevApi, BackupReadAndWriteSendRegisterRequests)
{
    npos::sys::dev::msg::BackupRegisters::Value value = 0;

    npos::sys::dev::api::backupRead(sender, device, 5, value);
    npos::sys::dev::api::backupWrite(sender, device, 6, value);

    CHECK_EQUAL(npos::sys::dev::msg::Type::BACKUP_REGISTERS, api.sent[0].type);
    CHECK_EQUAL(npos::sys::dev::msg::BackupRegisters::READ, api.sent[0].input.readWrite.mode);
    CHECK_EQUAL(npos::sys::dev::msg::BackupRegisters::WRITE, api.sent[1].input.readWrite.mode);
    CHECK_EQUAL(6, api.sent[1].input.readWrite.offset);
}

TEST(DevApi, TranscieverReadSendsReadRequestWithBuffer)
{
    npos::sys::dev::api::transcieverRead(sender, device, 16, etl::span<uint8_t>(buffer, sizeof(buffer)));

    CHECK_EQUAL(npos::sys::dev::msg::Type::TRANSCIEVER, sent().type);
    CHECK_EQUAL(npos::sys::dev::msg::Transciever::READ, sent().input.readWrite.mode);
    CHECK_EQUAL(16, sent().input.readWrite.length);
    POINTERS_EQUAL(buffer, sent().output.data);
}

TEST(DevApi, TranscieverWriteSendsWriteRequestWithData)
{
    npos::sys::dev::api::transcieverWrite(sender, device, etl::span<const uint8_t>(buffer, 12));

    CHECK_EQUAL(npos::sys::dev::msg::Transciever::WRITE, sent().input.readWrite.mode);
    CHECK_EQUAL(12, sent().input.size);
    POINTERS_EQUAL(buffer, sent().input.data);
}

TEST(DevApi, TimerRegisterSendsRequestTargetingTheSender)
{
    npos::sys::dev::api::timerRegister(sender, npos::sys::dev::msg::Timer::REPEATING, 500);

    CHECK_EQUAL(npos::sys::dev::msg::Type::TIMER, sent().type);
    CHECK_EQUAL(3, sent().input.link.target.portId);
    CHECK_EQUAL(4, sent().input.link.target.serviceId);
    CHECK_EQUAL(500, sent().input.link.attributes.value);
}
