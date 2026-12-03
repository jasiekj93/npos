/**
 * @file Api.test.cpp
 * @author Adrian Szczepanski
 * @date 03-12-2026
 */

#include "mock/RecordingApi.hpp"

#include <libnpos/sys/log/Api.hpp>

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

TEST_GROUP(LogApi)
{
    mock::RecordingApi api;
    Sender sender{api};

    void setup() override
    {
        sender.setId(4);
        npos::sys::log::api::recipient = { 2, 0 };
    }

    void teardown() override
    {
        npos::sys::log::api::recipient = npos::kernel::ipc::NULL_OID;
    }
};

TEST(LogApi, RecipientIsNullUntilSet)
{
    npos::sys::log::api::recipient = npos::kernel::ipc::NULL_OID;

    CHECK_TRUE(npos::sys::log::api::recipient == npos::kernel::ipc::NULL_OID);
}

TEST(LogApi, SyslogSendsToTheRecipient)
{
    npos::sys::log::api::syslog(sender, npos::sys::log::INFO) << "text" << npos::sys::log::endl;

    CHECK_EQUAL(1, api.sent.size());
    CHECK_EQUAL(npos::sys::log::msg::Type::SYSLOG, api.sent[0].type);
    CHECK_EQUAL(2, api.sent[0].recipient.portId);
    CHECK_EQUAL(npos::sys::log::INFO, api.sent[0].input.link.attributes.value);
}

TEST(LogApi, SyslogWithoutEndlSendsNothing)
{
    npos::sys::log::api::syslog(sender, npos::sys::log::DEBUG) << "text";

    CHECK_EQUAL(0, api.sent.size());
}

TEST(LogApi, RegisterNameSendsTheNameToTheRecipient)
{
    npos::sys::log::api::registerName(sender, "uc::Test");

    CHECK_EQUAL(1, api.sent.size());
    CHECK_EQUAL(npos::sys::log::msg::Type::REGISTER_NAME, api.sent[0].type);
    CHECK_EQUAL(2, api.sent[0].recipient.portId);
    CHECK_EQUAL(8, api.sent[0].input.size);
    CHECK_EQUAL(3, api.sent[0].sender.portId);
    CHECK_EQUAL(4, api.sent[0].sender.serviceId);
}
