/**
 * @file Api.test.cpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include "mock/RecordingApi.hpp"

#include <libnpos/sys/fs/Api.hpp>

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

TEST_GROUP(FsApi)
{
    mock::RecordingApi api;
    Sender sender{api};
    uint8_t buffer[8];
};

TEST(FsApi, StatSendsStatRequestWithEntryBuffer)
{
    npos::sys::fs::Info info;

    npos::sys::fs::api::stat(sender, "/a", info);

    CHECK_EQUAL(npos::sys::fs::msg::Type::STAT, api.sent[0].type);
    CHECK_EQUAL(2, api.sent[0].input.size);
    POINTERS_EQUAL(&info, api.sent[0].output.data);
}

TEST(FsApi, RenameSendsRenameRequest)
{
    npos::sys::fs::api::rename(sender, "/a", "/b");

    CHECK_EQUAL(1, api.sent.size());
    CHECK_EQUAL(npos::sys::fs::msg::Type::RENAME, api.sent[0].type);
}

TEST(FsApi, FileOpenSendsOpenRequest)
{
    npos::sys::fs::api::file::open(sender, "f.txt", npos::sys::fs::Flags::READ_ONLY);

    CHECK_EQUAL(1, api.sent.size());
    CHECK_EQUAL(npos::sys::fs::msg::Type::FILE_OPEN, api.sent[0].type);
}

TEST(FsApi, FileCloseSendsCloseRequestToFile)
{
    npos::sys::fs::api::file::close(sender, { 1, 2 });

    CHECK_EQUAL(npos::sys::fs::msg::Type::FILE_CLOSE, api.sent[0].type);
    CHECK_EQUAL(2, api.sent[0].recipient.serviceId);
}

TEST(FsApi, FileReadSendsReadRequest)
{
    npos::sys::fs::api::file::read(sender, { 1, 2 }, 4, etl::span<uint8_t>(buffer, sizeof(buffer)));

    CHECK_EQUAL(npos::sys::fs::msg::Type::FILE_READ, api.sent[0].type);
    CHECK_EQUAL(4, api.sent[0].input.readWrite.length);
}

TEST(FsApi, FileWriteSendsWriteRequest)
{
    npos::sys::fs::api::file::write(sender, { 1, 2 }, etl::span<const uint8_t>(buffer, 3));

    CHECK_EQUAL(npos::sys::fs::msg::Type::FILE_WRITE, api.sent[0].type);
    CHECK_EQUAL(3, api.sent[0].input.size);
}

TEST(FsApi, FileRemoveSendsRemoveRequest)
{
    npos::sys::fs::api::file::remove(sender, "f.txt");

    CHECK_EQUAL(npos::sys::fs::msg::Type::FILE_REMOVE, api.sent[0].type);
}

TEST(FsApi, DirOpenSendsOpenRequest)
{
    npos::sys::fs::api::dir::open(sender, "/");

    CHECK_EQUAL(npos::sys::fs::msg::Type::DIR_OPEN, api.sent[0].type);
}

TEST(FsApi, DirCloseSendsCloseRequestToDirectory)
{
    npos::sys::fs::api::dir::close(sender, { 1, 3 });

    CHECK_EQUAL(npos::sys::fs::msg::Type::DIR_CLOSE, api.sent[0].type);
    CHECK_EQUAL(3, api.sent[0].recipient.serviceId);
}

TEST(FsApi, DirMakeSendsMakeRequest)
{
    npos::sys::fs::api::dir::make(sender, "/new");

    CHECK_EQUAL(npos::sys::fs::msg::Type::DIR_MAKE, api.sent[0].type);
}

TEST(FsApi, DirRemoveSendsRemoveRequest)
{
    npos::sys::fs::api::dir::remove(sender, "/old");

    CHECK_EQUAL(npos::sys::fs::msg::Type::DIR_REMOVE, api.sent[0].type);
}

TEST(FsApi, DirReadSendsReadRequestWithEntryBuffer)
{
    npos::sys::fs::Info entry;

    npos::sys::fs::api::dir::read(sender, { 1, 3 }, entry);

    CHECK_EQUAL(npos::sys::fs::msg::Type::DIR_READ, api.sent[0].type);
    POINTERS_EQUAL(&entry, api.sent[0].output.data);
}
