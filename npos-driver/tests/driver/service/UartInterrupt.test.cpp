/**
 * @file UartInterrupt.test.cpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include "mock/FakeUart.hpp"
#include "mock/RecordingApi.hpp"

#include <libnpos/driver/service/UartInterrupt.hpp>

#include <CppUTest/TestHarness.h>

using npos::sys::dev::msg::Transciever;
using npos::driver::hal::Interrupt;
using npos::driver::hal::UartInterrupt;

TEST_GROUP(UartInterrupt)
{
    mock::RecordingApi api;
    mock::FakeUart uart;
    npos::driver::InterruptService::InterruptQueue<4> queue;
    npos::driver::service::UartInterrupt service{api, queue, uart, "uart0"};
    uint8_t rx[8];
    uint8_t tx[8];
    npos::kernel::ipc::Oid owner;

    void setup() override 
    { 
        service.setId(1);
        owner = { 3, 1 };
    }

    void open()
    {
        npos::sys::dev::msg::Open request("uart0");
        request.sender = owner;
        service.handleRequest(request);
        api.responded.clear();
    }

    void interrupt(npos::driver::hal::Interrupt::Code code, Interrupt::Value value = 0, Interrupt::Type type = Interrupt::UART)
    {
        uart.fire(type, code, value);
        service.processInterrupt();
    }

    Transciever read(size_t length = 4, npos::kernel::ipc::Oid sender = {0, 0}) 
    { 
        if(sender.portId == 0 && sender.serviceId == 0)
            sender = owner;
        auto msg = Transciever(sender, Transciever::READ, length, etl::span<uint8_t>(rx, sizeof(rx)));
        msg.sender = sender;
        return msg;
    }
    
    Transciever write(size_t length = 4, npos::kernel::ipc::Oid sender = {0, 0}) 
    { 
        if(sender.portId == 0 && sender.serviceId == 0)
            sender = owner;
        auto msg = Transciever(sender, Transciever::WRITE, length, etl::span<uint8_t>(tx, sizeof(tx)));
        msg.sender = sender;
        return msg;
    }
    
    uint8_t statusOfResponse() { return api.responded[0].output.status; }
};

TEST(UartInterrupt, UnsupportedOperationIsAnsweredWithNotSupported)
{
    open();
    auto request = read();
    request.input.readWrite.mode = 99;

    service.handleRequest(request);

    CHECK_EQUAL(1, api.responded.size());
    CHECK_EQUAL(npos::kernel::ipc::Message::STATUS_MESSAGE_NOT_SUPPORTED, statusOfResponse());
    CHECK_EQUAL(0, request.referenceCount);
}

TEST(UartInterrupt, AcceptsTranscieverAndOpenMessages)
{
    CHECK_TRUE(service.acceptsRequest(npos::sys::dev::msg::Type::TRANSCIEVER));
    CHECK_TRUE(service.acceptsRequest(npos::sys::dev::msg::Type::OPEN));
    CHECK_FALSE(service.acceptsRequest(npos::sys::dev::msg::Type::LED));
}

TEST(UartInterrupt, OpenInitializesUartOnceAndAnswersWithOid)
{
    npos::sys::dev::msg::Open request("uart0");
    request.sender = owner;

    service.handleRequest(request);
    service.handleRequest(request);

    CHECK_EQUAL(1, uart.initCount);
    CHECK_EQUAL(2, api.responded.size());
    CHECK_EQUAL(npos::sys::dev::msg::Open::SUCCESS, statusOfResponse());
}

TEST(UartInterrupt, OpenWithOtherNameIsIgnored)
{
    npos::sys::dev::msg::Open request("uart1");

    service.handleRequest(request);

    CHECK_EQUAL(0, api.responded.size());
}

TEST(UartInterrupt, OpenReportsInitFailure)
{
    uart.failInit = true;
    npos::sys::dev::msg::Open request("uart0");
    request.sender = owner;

    service.handleRequest(request);

    CHECK_EQUAL(npos::sys::dev::msg::Open::INIT_FAILURE, statusOfResponse());
}

TEST(UartInterrupt, TransferBeforeOpenIsRejected)
{
    auto request = read();

    service.handleRequest(request);

    CHECK_EQUAL(Transciever::NOT_INITIALIZED, statusOfResponse());
}

TEST(UartInterrupt, ReadStartsReceptionIntoRequestBuffer)
{
    open();
    auto request = read(4);

    service.handleRequest(request);

    POINTERS_EQUAL(rx, uart.received);
    CHECK_EQUAL(4, uart.receivedSize);
    CHECK_EQUAL(0, api.responded.size());
}

TEST(UartInterrupt, ReceiveCompleteAnswersWithLength)
{
    open();
    auto request = read(4);
    service.handleRequest(request);

    interrupt(UartInterrupt::RECEIVE_COMPLETE, 4);

    CHECK_EQUAL(Transciever::SUCCESS, statusOfResponse());
    CHECK_EQUAL(4, api.responded[0].output.readWrite.length);
}

TEST(UartInterrupt, SecondReadWhileBusyIsRejected)
{
    open();
    auto first = read();
    auto second = read();
    service.handleRequest(first);

    service.handleRequest(second);

    CHECK_EQUAL(Transciever::BUSY, statusOfResponse());
    CHECK_EQUAL(0, api.responded[0].output.readWrite.length);
}

TEST(UartInterrupt, ReadFailureIsReportedAndFreesTheSlot)
{
    open();
    uart.failReceive = true;
    auto request = read();

    service.handleRequest(request);

    CHECK_EQUAL(Transciever::DEVICE_ERROR, statusOfResponse());
    CHECK_EQUAL(0, api.responded[0].output.readWrite.length);

    uart.failReceive = false;
    auto again = read();
    service.handleRequest(again);

    CHECK_EQUAL(1, api.responded.size());
}

TEST(UartInterrupt, WriteStartsTransmission)
{
    open();
    auto request = write(6);

    service.handleRequest(request);

    POINTERS_EQUAL(tx, uart.transmitted);
    CHECK_EQUAL(6, uart.transmittedSize);
}

TEST(UartInterrupt, TransmitCompleteAnswersWithLength)
{
    open();
    auto request = write(6);
    service.handleRequest(request);

    interrupt(UartInterrupt::TRANSMIT_COMPLETE);

    CHECK_EQUAL(Transciever::SUCCESS, statusOfResponse());
    CHECK_EQUAL(6, api.responded[0].output.readWrite.length);
}

TEST(UartInterrupt, SecondWriteWhileBusyIsRejected)
{
    open();
    auto first = write();
    auto second = write();
    service.handleRequest(first);

    service.handleRequest(second);

    CHECK_EQUAL(Transciever::BUSY, statusOfResponse());
}

TEST(UartInterrupt, WriteFailureIsReported)
{
    open();
    uart.failTransmit = true;
    auto request = write();

    service.handleRequest(request);

    CHECK_EQUAL(Transciever::DEVICE_ERROR, statusOfResponse());
    CHECK_EQUAL(0, api.responded[0].output.readWrite.length);
}

TEST(UartInterrupt, ReadAndWriteCanRunTogether)
{
    open();
    auto reading = read();
    auto writing = write();
    service.handleRequest(reading);
    service.handleRequest(writing);

    interrupt(UartInterrupt::TRANSMIT_COMPLETE);
    interrupt(UartInterrupt::RECEIVE_COMPLETE);

    CHECK_EQUAL(2, api.responded.size());
    CHECK_EQUAL(Transciever::SUCCESS, api.responded[0].output.status);
    CHECK_EQUAL(Transciever::SUCCESS, api.responded[1].output.status);
}

TEST(UartInterrupt, ErrorInterruptFailsPendingRead)
{
    open();
    auto request = read();
    service.handleRequest(request);

    interrupt(UartInterrupt::ERROR);

    CHECK_EQUAL(Transciever::DEVICE_ERROR, statusOfResponse());
    CHECK_EQUAL(0, request.referenceCount);
}

TEST(UartInterrupt, ErrorInterruptFailsPendingWriteWhenNoRead)
{
    open();
    auto request = write();
    service.handleRequest(request);

    interrupt(UartInterrupt::ERROR);

    CHECK_EQUAL(Transciever::DEVICE_ERROR, statusOfResponse());
    CHECK_EQUAL(0, request.referenceCount);
}

TEST(UartInterrupt, CompletionWithoutRequestIsIgnored)
{
    open();

    interrupt(UartInterrupt::TRANSMIT_COMPLETE);
    interrupt(UartInterrupt::RECEIVE_COMPLETE);
    interrupt(UartInterrupt::ERROR);

    CHECK_EQUAL(0, api.responded.size());
}

TEST(UartInterrupt, InterruptFromOtherPeripheralIsIgnored)
{
    open();
    auto request = write();
    service.handleRequest(request);

    interrupt(UartInterrupt::TRANSMIT_COMPLETE, 0, Interrupt::HASH_INT);

    CHECK_EQUAL(0, api.responded.size());
}

TEST(UartInterrupt, UnknownEventIsIgnored)
{
    open();
    auto request = write();
    service.handleRequest(request);

    interrupt(0x7F);

    CHECK_EQUAL(0, api.responded.size());
}

TEST(UartInterrupt, RejectsOpenFromDifferentOwnerWhenLocked)
{
    open();
    
    npos::sys::dev::msg::Open request("uart0");
    request.sender = { 3, 2 };  // different owner
    
    service.handleRequest(request);
    
    CHECK_EQUAL(npos::sys::dev::msg::Open::LOCKED, statusOfResponse());
}

TEST(UartInterrupt, RejectsTransferFromDifferentOwner)
{
    open();
    
    auto request = read(4, { 3, 2 });  // different owner
    
    service.handleRequest(request);
    
    CHECK_EQUAL(Transciever::LOCKED, statusOfResponse());
}
