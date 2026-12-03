/**
 * @file Message.test.cpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <libnpos/kernel/ipc/Message.hpp>

#include <CppUTest/TestHarness.h>

TEST_GROUP(Message)
{
};

TEST(Message, DefaultsToNullSenderRecipientRequestAndNoReferences)
{
    npos::kernel::ipc::Message message;

    CHECK_EQUAL(npos::kernel::ipc::NULL_PORT, message.sender.portId);
    CHECK_EQUAL(npos::kernel::ipc::NULL_SERVICE, message.sender.serviceId);
    CHECK_EQUAL(npos::kernel::ipc::NULL_PORT, message.recipient.portId);
    CHECK_EQUAL(npos::kernel::ipc::NULL_SERVICE, message.recipient.serviceId);
    CHECK_EQUAL(0, message.referenceCount);
}

TEST(Message, OutputStatusDefaultsToNotSupported)
{
    npos::kernel::ipc::Message message;

    CHECK_EQUAL(npos::kernel::ipc::Message::STATUS_MESSAGE_NOT_SUPPORTED, message.output.status);
}

TEST(Message, InputRawOverlapsTypedFields)
{
    npos::kernel::ipc::Message message;
    message.input.readWrite = {};
    message.input.readWrite.mode = 5;

    CHECK_EQUAL(npos::kernel::ipc::Message::RAW_SIZE, sizeof(message.input.raw));
    CHECK_TRUE(sizeof(message.input.readWrite) <= sizeof(message.input.raw));
    CHECK_TRUE(sizeof(message.input.link) <= sizeof(message.input.raw));
}

TEST(Message, OutputRawOverlapsTypedFields)
{
    npos::kernel::ipc::Message message;

    CHECK_EQUAL(npos::kernel::ipc::Message::RAW_SIZE, sizeof(message.output.raw));
    CHECK_TRUE(sizeof(message.output.open) <= sizeof(message.output.raw));
    CHECK_TRUE(sizeof(message.output.readWrite) <= sizeof(message.output.raw));
}
