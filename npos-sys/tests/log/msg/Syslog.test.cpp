/**
 * @file Syslog.test.cpp
 * @author Adrian Szczepanski
 * @date 03-12-2026
 */

#include <libnpos/sys/log/msg/Syslog.hpp>

#include <CppUTest/TestHarness.h>

TEST_GROUP(Syslog)
{
};

TEST(Syslog, StoresSenderRecipientLevelAndText)
{
    npos::sys::log::msg::Syslog request({ 1, 2 }, { 3, 0 }, npos::sys::log::ERROR, "disk failure", false);

    CHECK_EQUAL(npos::sys::log::msg::Type::SYSLOG, request.type);
    CHECK_EQUAL(3, request.recipient.portId);
    CHECK_EQUAL(1, request.getSender().portId);
    CHECK_EQUAL(2, request.getSender().serviceId);
    CHECK_EQUAL(npos::sys::log::ERROR, request.getLevel());
    CHECK_TRUE(request.getMessage() == "disk failure");
    CHECK_FALSE(request.getOverflow());
}

TEST(Syslog, CarriesTheOverflowFlag)
{
    npos::sys::log::msg::Syslog request({ 1, 2 }, { 3, 0 }, npos::sys::log::DEBUG, "", true);

    CHECK_TRUE(request.getOverflow());
}

TEST(Syslog, UsesTheCompatibleMessageRange)
{
    CHECK_EQUAL(npos::kernel::ipc::CLI_MESSAGE_TYPE, npos::sys::log::msg::Type::SYSLOG);
    CHECK_EQUAL(npos::kernel::ipc::CLI_MESSAGE_TYPE + 1, npos::sys::log::msg::Type::REGISTER_NAME);
}
