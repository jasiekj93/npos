/**
 * @file RegisterName.test.cpp
 * @author Adrian Szczepanski
 * @date 03-12-2026
 */

#include <libnpos/sys/log/msg/RegisterName.hpp>

#include <CppUTest/TestHarness.h>

TEST_GROUP(RegisterName)
{
};

TEST(RegisterName, StoresRecipientAndName)
{
    npos::sys::log::msg::RegisterName request({ 2, 0 }, "uc::Test");

    CHECK_EQUAL(npos::sys::log::msg::Type::REGISTER_NAME, request.type);
    CHECK_EQUAL(2, request.recipient.portId);
    CHECK_TRUE(request.getName() == "uc::Test");
}

TEST(RegisterName, ResponseCarriesStatus)
{
    npos::sys::log::msg::RegisterName request({ 2, 0 }, "x");

    request.setStatus(npos::sys::log::msg::RegisterName::NO_MEMORY);

    CHECK_EQUAL(npos::sys::log::msg::RegisterName::NO_MEMORY, request.getStatus());
}
