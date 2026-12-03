/**
 * @file LogStream.test.cpp
 * @author Adrian Szczepanski
 * @date 03-12-2026
 */

#include <etl/string.h>
#include <etl/vector.h>

#include <libnpos/sys/log/LogStream.hpp>
#include <libnpos/sys/log/msg/Syslog.hpp>

#include <CppUTest/TestHarness.h>

namespace
{
    // The text of a log lives in the stream's buffer, so it has to be copied while the message is sent.
    class CapturingApi : public npos::kernel::ipc::Service::Api
    {
    public:
        struct Entry
        {
            etl::string<256> text;
            npos::sys::log::Level level;
            bool overflow;
            npos::kernel::ipc::Oid sender;
            npos::kernel::ipc::Oid recipient;
        };

        void send(npos::kernel::ipc::Service& sender, npos::kernel::ipc::Message& message) override
        {
            message.sender = sender.getOid();
            auto& log = static_cast<npos::sys::log::msg::Syslog&>(message);
            auto text = log.getMessage();

            Entry entry;
            entry.text.assign(text.data(), text.size());
            entry.level = log.getLevel();
            entry.overflow = log.getOverflow();
            entry.sender = log.getSender();
            entry.recipient = message.recipient;
            entries.push_back(entry);
        }

        void respond(npos::kernel::ipc::Message&) override {}
        npos::kernel::ipc::PortId getPortId() const override { return 3; }

        etl::vector<Entry, 8> entries;
    };

    class Sender : public npos::kernel::ipc::Service
    {
    public:
        using npos::kernel::ipc::Service::Service;
        void handleRequest(npos::kernel::ipc::Message&) override {}
        void handleResponse(npos::kernel::ipc::Message&) override {}
        bool acceptsRequest(npos::kernel::ipc::Message::Type) const override { return false; }
    };
}

TEST_GROUP(LogStream)
{
    CapturingApi api;
    Sender sender{api};
    npos::kernel::ipc::Oid recipient = { 7, 0 };
    npos::sys::log::LogStream stream{sender, recipient, npos::sys::log::WARNING};

    void setup() override { sender.setId(4); }
};

TEST(LogStream, EndlSendsTheCollectedTextToTheRecipient)
{
    stream << "hello " << "world" << npos::sys::log::endl;

    CHECK_EQUAL(1, api.entries.size());
    STRCMP_EQUAL("hello world", api.entries[0].text.c_str());
    CHECK_EQUAL(npos::sys::log::WARNING, api.entries[0].level);
    CHECK_FALSE(api.entries[0].overflow);
    CHECK_EQUAL(7, api.entries[0].recipient.portId);
    CHECK_EQUAL(3, api.entries[0].sender.portId);
    CHECK_EQUAL(4, api.entries[0].sender.serviceId);
}

TEST(LogStream, EndlStartsANewMessage)
{
    stream << "first" << npos::sys::log::endl;
    stream << "second" << npos::sys::log::endl;

    CHECK_EQUAL(2, api.entries.size());
    STRCMP_EQUAL("first", api.entries[0].text.c_str());
    STRCMP_EQUAL("second", api.entries[1].text.c_str());
}

TEST(LogStream, FormatsNumbersAsDecimal)
{
    stream << -12 << " " << 34u << " " << 56ul << npos::sys::log::endl;

    STRCMP_EQUAL("-12 34 56", api.entries[0].text.c_str());
}

TEST(LogStream, FormatsByteAsTwoHexDigits)
{
    stream << static_cast<uint8_t>(0x0A) << static_cast<uint8_t>(0xFF) << npos::sys::log::endl;

    STRCMP_EQUAL("0aff", api.entries[0].text.c_str());
}

TEST(LogStream, FormatsSpansAndVectorsAsHex)
{
    const uint8_t bytes[] = { 0x01, 0xAB };
    etl::vector<uint8_t, 4> vector;
    vector.push_back(0x10);
    vector.push_back(0x20);

    stream << etl::span<const uint8_t>(bytes, sizeof(bytes)) << " " << vector << npos::sys::log::endl;

    STRCMP_EQUAL("01ab 1020", api.entries[0].text.c_str());
}

TEST(LogStream, FormatsBooleans)
{
    stream << true << " " << false << npos::sys::log::endl;

    STRCMP_EQUAL("true false", api.entries[0].text.c_str());
}

TEST(LogStream, TextLongerThanTheBufferSetsTheOverflowFlagAndIsDropped)
{
    etl::string<npos::sys::log::LogStream::MAX_MESSAGE_LENGTH + 1> tooLong(npos::sys::log::LogStream::MAX_MESSAGE_LENGTH + 1, 'x');

    stream << "ok " << etl::string_view(tooLong.c_str(), tooLong.size()) << " more" << npos::sys::log::endl;

    STRCMP_EQUAL("ok ", api.entries[0].text.c_str());
    CHECK_TRUE(api.entries[0].overflow);
}

TEST(LogStream, OverflowIsClearedAfterEndl)
{
    etl::string<npos::sys::log::LogStream::MAX_MESSAGE_LENGTH + 1> tooLong(npos::sys::log::LogStream::MAX_MESSAGE_LENGTH + 1, 'x');
    stream << etl::string_view(tooLong.c_str(), tooLong.size()) << npos::sys::log::endl;

    stream << "fine" << npos::sys::log::endl;

    CHECK_TRUE(api.entries[0].overflow);
    CHECK_FALSE(api.entries[1].overflow);
    STRCMP_EQUAL("fine", api.entries[1].text.c_str());
}
