/**
 * @file Littlefs.test.cpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include "mock/FakeBus.hpp"
#include "mock/FakeICache.hpp"
#include "mock/RamFlash.hpp"

#include <etl/array.h>
#include <etl/span.h>

#include <libnpos/littlefs/task/Littlefs.hpp>
#include <libnpos/sys/fs/Api.hpp>

#include <CppUTest/TestHarness.h>

using namespace npos::sys::fs;
using namespace npos::littlefs;

TEST_GROUP(Littlefs)
{
    static constexpr size_t SLOTS = 2;

    mock::FakeBus bus;
    mock::RamFlash flash;
    mock::FakeICache icache;
    task::LittlefsStatic<8, SLOTS> filesystem{3, bus, flash, &icache};
    npos::kernel::ipc::Oid owner{2, 0};

    void setup() override
    {
        filesystem.setId(2);
        filesystem.initialize();
    }

    void run(npos::kernel::ipc::Message& message)
    {
        message.sender = owner;
        filesystem.receiveRequest(message);
        filesystem.process();
    }

    npos::kernel::ipc::Oid open(const char* path, uint32_t flags)
    {
        msg::file::Open request(path, flags);
        run(request);
        CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
        return request.getOpened();
    }

    void close(npos::kernel::ipc::Oid file)
    {
        msg::file::Close request(file);
        run(request);
        CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
    }

    void write(const char* path, const char* text, uint32_t flags = Flags::WRITE_ONLY | Flags::CREATE | Flags::TRUNCATE)
    {
        auto file = open(path, flags);
        msg::file::Write request(file, etl::span<const uint8_t>(reinterpret_cast<const uint8_t*>(text), strlen(text)));
        run(request);
        CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
        CHECK_EQUAL(strlen(text), request.getOutputLength());
        close(file);
    }

    npos::kernel::ipc::Oid openDir(const char* path)
    {
        msg::dir::Open request(path);
        run(request);
        CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
        return request.getOpened();
    }
};

TEST(Littlefs, KeepsPriority)
{
    CHECK_EQUAL(3, filesystem.getPriority());
}

TEST(Littlefs, InitializeInitializesCacheAndFormatsBlankFlash)
{
    CHECK_EQUAL(1, icache.initCount);
    CHECK_TRUE(flash.programCount > 0);
}

TEST(Littlefs, InitializeWorksWithoutICache)
{
    mock::RamFlash otherFlash;
    task::LittlefsStatic<2, SLOTS> other(3, bus, otherFlash, nullptr);

    other.initialize();

    CHECK_TRUE(otherFlash.programCount > 0);
}

TEST(Littlefs, InitializeSurvivesFlashThatCannotBeProgrammed)
{
    mock::RamFlash brokenFlash;
    brokenFlash.failUnlock = true;
    task::LittlefsStatic<2, SLOTS> other(3, bus, brokenFlash, nullptr);

    other.initialize();

    CHECK_EQUAL(0, brokenFlash.programCount);
}

TEST(Littlefs, AcceptsFileAndDirectoryMessagesOnly)
{
    CHECK_TRUE(filesystem.accepts(msg::Type::FILE_OPEN));
    CHECK_TRUE(filesystem.accepts(msg::Type::FILE_CLOSE));
    CHECK_TRUE(filesystem.accepts(msg::Type::FILE_READ));
    CHECK_TRUE(filesystem.accepts(msg::Type::FILE_WRITE));
    CHECK_TRUE(filesystem.accepts(msg::Type::DIR_OPEN));
    CHECK_TRUE(filesystem.accepts(msg::Type::DIR_CLOSE));
    CHECK_TRUE(filesystem.accepts(msg::Type::DIR_READ));
    CHECK_TRUE(filesystem.accepts(msg::Type::DIR_MAKE));
    CHECK_TRUE(filesystem.accepts(msg::Type::STAT));
    CHECK_TRUE(filesystem.accepts(msg::Type::RENAME));
    CHECK_FALSE(filesystem.accepts(npos::kernel::ipc::DEVICE_MESSAGE_TYPE));
}

TEST(Littlefs, IsReadyOnlyWithQueuedMessages)
{
    msg::file::Open request("a", Flags::READ_ONLY);
    request.sender = owner;

    CHECK_FALSE(filesystem.isReady());

    filesystem.receiveRequest(request);

    CHECK_TRUE(filesystem.isReady());

    filesystem.process();

    CHECK_FALSE(filesystem.isReady());
}

TEST(Littlefs, ReceiveReleasesMessagesWhenQueueIsFull)
{
    mock::RamFlash smallFlash;
    task::LittlefsStatic<1, SLOTS> small(3, bus, smallFlash, nullptr);
    small.initialize();
    msg::file::Open a("a", Flags::READ_ONLY), b("b", Flags::READ_ONLY);
    a.sender = owner;
    b.sender = owner;

    small.receiveRequest(a);
    small.receiveRequest(b);

    CHECK_EQUAL(1, bus.released.size());
    POINTERS_EQUAL(&b, bus.released[0]);

    small.process();

    CHECK_FALSE(small.isReady());
}

TEST(Littlefs, ReceivedResponsesAreReleased)
{
    npos::kernel::ipc::Message message;

    filesystem.receiveResponse(message);

    CHECK_FALSE(filesystem.isReady());
    CHECK_EQUAL(1, bus.released.size());
}

TEST(Littlefs, ProcessWithoutMessagesDoesNothing)
{
    filesystem.process();

    CHECK_EQUAL(0, bus.responded.size());
}

TEST(Littlefs, ProcessReleasesTheMessage)
{
    msg::file::Open request("a", Flags::READ_ONLY);

    run(request);

    CHECK_EQUAL(1, bus.released.size());
}

TEST(Littlefs, AnswersUnknownMessageTypesWithNotSupported)
{
    npos::kernel::ipc::Message message;
    message.type = npos::kernel::ipc::DEVICE_MESSAGE_TYPE;
    message.output.status = 0;

    run(message);

    CHECK_EQUAL(1, bus.responded.size());
    CHECK_EQUAL(npos::kernel::ipc::Message::STATUS_MESSAGE_NOT_SUPPORTED, message.output.status);
}

TEST(Littlefs, UnknownRequestHandlerAnswersNotSupported)
{
    npos::kernel::ipc::Message message;
    message.output.status = 0;

    filesystem.handleUnknownRequest(message);

    CHECK_EQUAL(1, bus.responded.size());
    POINTERS_EQUAL(&message, bus.responded[0]);
    CHECK_EQUAL(npos::kernel::ipc::Message::STATUS_MESSAGE_NOT_SUPPORTED, message.output.status);
}

TEST(Littlefs, RequestsAreAnsweredWithIoErrorWhenFilesystemIsNotMounted)
{
    mock::RamFlash brokenFlash;
    brokenFlash.failUnlock = true;
    task::LittlefsStatic<2, SLOTS> other(3, bus, brokenFlash, nullptr);
    other.initialize();
    msg::file::Open request("a", Flags::READ_ONLY);
    request.sender = owner;

    other.receiveRequest(request);
    other.process();

    CHECK_EQUAL(1, bus.responded.size());
    CHECK_EQUAL(msg::Status::IO_ERROR, request.getStatus());
}

TEST(Littlefs, OpeningMissingFileFails)
{
    msg::file::Open request("missing.txt", Flags::READ_ONLY);

    run(request);

    CHECK_EQUAL(msg::Status::NO_DIR_ENTRY, request.getStatus());
    CHECK_EQUAL(1, bus.responded.size());
}

TEST(Littlefs, OpenedFileOidPointsAtThisPortAndSlot)
{
    auto file = open("a.txt", Flags::WRITE_ONLY | Flags::CREATE);

    CHECK_EQUAL(2, file.portId);
    CHECK_EQUAL(0, file.serviceId);
}

TEST(Littlefs, OpenFailsWithNoMemoryWhenAllSlotsAreUsed)
{
    open("a", Flags::WRITE_ONLY | Flags::CREATE);
    open("b", Flags::WRITE_ONLY | Flags::CREATE);
    msg::file::Open request("c", Flags::WRITE_ONLY | Flags::CREATE);

    run(request);

    CHECK_EQUAL(msg::Status::NO_MEMORY, request.getStatus());
}

TEST(Littlefs, ClosedSlotCanBeReused)
{
    auto first = open("a", Flags::WRITE_ONLY | Flags::CREATE);
    open("b", Flags::WRITE_ONLY | Flags::CREATE);
    close(first);

    auto again = open("c", Flags::WRITE_ONLY | Flags::CREATE);

    CHECK_EQUAL(first.serviceId, again.serviceId);
}

TEST(Littlefs, WrittenDataCanBeReadBack)
{
    write("hello.txt", "Hello, World!");
    auto file = open("hello.txt", Flags::READ_ONLY);
    uint8_t buffer[32] = {};

    msg::file::Read request(file, sizeof(buffer), etl::span<uint8_t>(buffer, sizeof(buffer)));
    run(request);

    CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
    CHECK_EQUAL(13, request.getOutputLength());
    STRCMP_EQUAL("Hello, World!", reinterpret_cast<const char*>(buffer));
    close(file);
}

TEST(Littlefs, ReadAtEndOfFileReturnsZeroLength)
{
    write("a", "xy");
    auto file = open("a", Flags::READ_ONLY);
    uint8_t buffer[8];
    msg::file::Read first(file, sizeof(buffer), etl::span<uint8_t>(buffer, sizeof(buffer)));
    run(first);

    msg::file::Read second(file, sizeof(buffer), etl::span<uint8_t>(buffer, sizeof(buffer)));
    run(second);

    CHECK_EQUAL(2, first.getOutputLength());
    CHECK_EQUAL(0, second.getOutputLength());
    CHECK_EQUAL(msg::Status::SUCCESS, second.getStatus());
}

TEST(Littlefs, AppendKeepsExistingContent)
{
    write("a", "abc");
    write("a", "def", Flags::WRITE_ONLY | Flags::APPEND);
    auto file = open("a", Flags::READ_ONLY);
    uint8_t buffer[16] = {};
    msg::file::Read request(file, sizeof(buffer), etl::span<uint8_t>(buffer, sizeof(buffer)));

    run(request);

    CHECK_EQUAL(6, request.getOutputLength());
    STRCMP_EQUAL("abcdef", reinterpret_cast<const char*>(buffer));
}

TEST(Littlefs, TruncateDiscardsExistingContent)
{
    write("a", "abcdef");
    write("a", "x");
    auto file = open("a", Flags::READ_ONLY);
    uint8_t buffer[16] = {};
    msg::file::Read request(file, sizeof(buffer), etl::span<uint8_t>(buffer, sizeof(buffer)));

    run(request);

    CHECK_EQUAL(1, request.getOutputLength());
}

TEST(Littlefs, ExclusiveCreateOfExistingFileFails)
{
    write("a", "x");
    msg::file::Open request("a", Flags::WRITE_ONLY | Flags::CREATE | Flags::EXCLUSIVE);

    run(request);

    CHECK_EQUAL(msg::Status::ENTRY_EXISTS, request.getStatus());
}

TEST(Littlefs, CloseOfUnknownFileFails)
{
    msg::file::Close request({ 2, 0 });

    run(request);

    CHECK_EQUAL(msg::Status::BAD_FILE_NUMBER, request.getStatus());
}

TEST(Littlefs, CloseOfOutOfRangeFileFails)
{
    msg::file::Close request({ 2, 99 });

    run(request);

    CHECK_EQUAL(msg::Status::BAD_FILE_NUMBER, request.getStatus());
}

TEST(Littlefs, ReadOfUnknownFileFails)
{
    uint8_t buffer[4];
    msg::file::Read request({ 2, 0 }, 4, etl::span<uint8_t>(buffer, sizeof(buffer)));

    run(request);

    CHECK_EQUAL(msg::Status::BAD_FILE_NUMBER, request.getStatus());
}

TEST(Littlefs, WriteToUnknownFileFails)
{
    const uint8_t data[2] = { 1, 2 };
    msg::file::Write request({ 2, 0 }, etl::span<const uint8_t>(data, sizeof(data)));

    run(request);

    CHECK_EQUAL(msg::Status::BAD_FILE_NUMBER, request.getStatus());
}

TEST(Littlefs, WriteReportsFlashFailure)
{
    auto file = open("a", Flags::WRITE_ONLY | Flags::CREATE);
    flash.failProgram = true;
    uint8_t data[512];
    memset(data, 'x', sizeof(data));
    msg::file::Write write(file, etl::span<const uint8_t>(data, sizeof(data)));
    run(write);
    msg::file::Close close(file);

    run(close);

    CHECK_TRUE(close.getStatus() != msg::Status::SUCCESS or write.getStatus() != msg::Status::SUCCESS);
}

TEST(Littlefs, ProgrammingDisablesAndReenablesICache)
{
    auto disabledBefore = icache.disableCount;

    write("a", "x");

    CHECK_TRUE(icache.disableCount > disabledBefore);
    CHECK_EQUAL(icache.disableCount, icache.enableCount - 0);
}

TEST(Littlefs, OpenInDirectoryThatDoesNotExistFails)
{
    msg::file::Open request("nodir/a", Flags::WRITE_ONLY | Flags::CREATE);

    run(request);

    CHECK_EQUAL(msg::Status::NO_DIR_ENTRY, request.getStatus());
}

TEST(Littlefs, OpeningDirectoryAsFileFails)
{
    msg::file::Open request("/", Flags::READ_ONLY);

    run(request);

    CHECK_EQUAL(msg::Status::IS_A_DIRECTORY, request.getStatus());
}

TEST(Littlefs, OpeningRootDirectorySucceeds)
{
    auto dir = openDir("/");

    CHECK_EQUAL(2, dir.portId);
    CHECK_EQUAL(0, dir.serviceId);
}

TEST(Littlefs, OpeningMissingDirectoryFails)
{
    msg::dir::Open request("/nothing");

    run(request);

    CHECK_EQUAL(msg::Status::NO_DIR_ENTRY, request.getStatus());
}

TEST(Littlefs, OpeningFileAsDirectoryFails)
{
    write("a", "x");
    msg::dir::Open request("a");

    run(request);

    CHECK_EQUAL(msg::Status::NOT_A_DIRECTORY, request.getStatus());
}

TEST(Littlefs, DirectoryOpenFailsWithNoMemoryWhenAllSlotsAreUsed)
{
    openDir("/");
    openDir("/");
    msg::dir::Open request("/");

    run(request);

    CHECK_EQUAL(msg::Status::NO_MEMORY, request.getStatus());
}

TEST(Littlefs, EmptyDirectoryEndsImmediately)
{
    auto dir = openDir("/");
    Info entry;
    msg::dir::Read request(dir, static_cast<Info&>(entry));

    run(request);

    CHECK_EQUAL(msg::Status::END_OF_DIRECTORY, request.getStatus());
}

TEST(Littlefs, DirectoryListsFilesWithSizeAndSkipsDotEntries)
{
    write("a.txt", "12345");
    write("b.txt", "1");
    auto dir = openDir("/");
    Info entry;
    int count = 0;
    bool foundA = false;

    for(;;)
    {
        msg::dir::Read request(dir, static_cast<Info&>(entry));
        run(request);

        if(request.getStatus() == msg::Status::END_OF_DIRECTORY)
            break;

        CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
        CHECK_TRUE(entry.getName() != "." and entry.getName() != "..");
        CHECK_EQUAL(Info::FILE, entry.type);

        if(entry.getName() == "a.txt")
        {
            foundA = true;
            CHECK_EQUAL(5, entry.size);
        }

        count++;
    }

    CHECK_EQUAL(2, count);
    CHECK_TRUE(foundA);
}

TEST(Littlefs, DirectoryCloseFreesTheSlot)
{
    auto first = openDir("/");
    openDir("/");
    msg::dir::Close close(first);
    run(close);

    CHECK_EQUAL(msg::Status::SUCCESS, close.getStatus());

    auto again = openDir("/");

    CHECK_EQUAL(first.serviceId, again.serviceId);
}

TEST(Littlefs, DirectoryCloseOfUnknownDirectoryFails)
{
    msg::dir::Close request({ 2, 0 });

    run(request);

    CHECK_EQUAL(msg::Status::BAD_FILE_NUMBER, request.getStatus());
}

TEST(Littlefs, DirectoryReadOfUnknownDirectoryFails)
{
    Info entry;
    msg::dir::Read request({ 2, 7 }, entry);

    run(request);

    CHECK_EQUAL(msg::Status::BAD_FILE_NUMBER, request.getStatus());
}

TEST(Littlefs, FileAndDirectoryHandlesAreIndependent)
{
    auto file = open("a", Flags::WRITE_ONLY | Flags::CREATE);
    auto dir = openDir("/");

    CHECK_EQUAL(file.serviceId, dir.serviceId);

    msg::dir::Close closeDir(dir);
    run(closeDir);

    CHECK_EQUAL(msg::Status::SUCCESS, closeDir.getStatus());
    close(file);
}

TEST(Littlefs, DataSurvivesRemount)
{
    write("keep.txt", "persistent");

    task::LittlefsStatic<4, SLOTS> remounted(3, bus, flash, nullptr);
    remounted.setId(2);
    remounted.initialize();
    msg::file::Open request("keep.txt", Flags::READ_ONLY);
    request.sender = owner;
    remounted.receiveRequest(request);
    remounted.process();

    CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
}

TEST(Littlefs, MakeDirectoryCreatesIt)
{
    msg::dir::Make request("docs");

    run(request);

    CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
    auto dir = openDir("docs");
    Info entry;
    msg::dir::Read read(openDir("/"), entry);
    run(read);
    CHECK_EQUAL(msg::Status::SUCCESS, read.getStatus());
    CHECK_EQUAL(Info::DIRECTORY, entry.type);
    CHECK_TRUE(entry.getName() == "docs");
    CHECK_EQUAL(2, dir.portId);
}

TEST(Littlefs, MakeExistingDirectoryFails)
{
    msg::dir::Make first("docs"), second("docs");

    run(first);
    run(second);

    CHECK_EQUAL(msg::Status::ENTRY_EXISTS, second.getStatus());
}

TEST(Littlefs, MakeDirectoryWithoutParentFails)
{
    msg::dir::Make request("missing/child");

    run(request);

    CHECK_EQUAL(msg::Status::NO_DIR_ENTRY, request.getStatus());
}

TEST(Littlefs, FilesCanBeCreatedInMadeDirectory)
{
    msg::dir::Make make("docs");
    run(make);

    write("docs/a.txt", "x");
    Info entry;
    msg::dir::Read read(openDir("docs"), entry);
    run(read);

    CHECK_EQUAL(msg::Status::SUCCESS, read.getStatus());
    CHECK_EQUAL(Info::FILE, entry.type);
    CHECK_TRUE(entry.getName() == "a.txt");
}


TEST(Littlefs, RemoveFileDeletesIt)
{
    write("a.txt", "x");
    msg::file::Remove remove("a.txt");

    run(remove);

    CHECK_EQUAL(msg::Status::SUCCESS, remove.getStatus());
    msg::file::Open open("a.txt", Flags::READ_ONLY);
    run(open);
    CHECK_EQUAL(msg::Status::NO_DIR_ENTRY, open.getStatus());
}

TEST(Littlefs, RemoveMissingFileFails)
{
    msg::file::Remove remove("missing");

    run(remove);

    CHECK_EQUAL(msg::Status::NO_DIR_ENTRY, remove.getStatus());
}

TEST(Littlefs, RemoveFileRejectsDirectory)
{
    msg::dir::Make make("docs");
    run(make);
    msg::file::Remove remove("docs");

    run(remove);

    CHECK_EQUAL(msg::Status::IS_A_DIRECTORY, remove.getStatus());
}

TEST(Littlefs, RemoveDirectoryDeletesEmptyDirectory)
{
    msg::dir::Make make("docs");
    run(make);
    msg::dir::Remove remove("docs");

    run(remove);

    CHECK_EQUAL(msg::Status::SUCCESS, remove.getStatus());
    msg::dir::Open open("docs");
    run(open);
    CHECK_EQUAL(msg::Status::NO_DIR_ENTRY, open.getStatus());
}

TEST(Littlefs, RemoveNotEmptyDirectoryFails)
{
    msg::dir::Make make("docs");
    run(make);
    write("docs/a.txt", "x");
    msg::dir::Remove remove("docs");

    run(remove);

    CHECK_EQUAL(msg::Status::DIRECTORY_NOT_EMPTY, remove.getStatus());
}

TEST(Littlefs, RemoveDirectoryRejectsFile)
{
    write("a.txt", "x");
    msg::dir::Remove remove("a.txt");

    run(remove);

    CHECK_EQUAL(msg::Status::NOT_A_DIRECTORY, remove.getStatus());
}

TEST(Littlefs, StatDescribesFile)
{
    write("a.txt", "hello");
    Info info;
    msg::Stat request("a.txt", info);

    run(request);

    CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
    POINTERS_EQUAL(&request, bus.responded.back());
    CHECK_EQUAL(Info::FILE, info.type);
    CHECK_EQUAL(5, info.size);
    CHECK_TRUE(info.getName() == "a.txt");
}

TEST(Littlefs, StatDescribesEmptyFile)
{
    write("empty", "");
    Info info;
    msg::Stat request("empty", info);

    run(request);

    CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
    CHECK_EQUAL(Info::FILE, info.type);
    CHECK_EQUAL(0, info.size);
}

TEST(Littlefs, StatDescribesDirectory)
{
    msg::dir::Make make("docs");
    run(make);
    Info info;
    msg::Stat request("docs", info);

    run(request);

    CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
    CHECK_EQUAL(Info::DIRECTORY, info.type);
    CHECK_TRUE(info.getName() == "docs");
}

TEST(Littlefs, StatDescribesRootDirectory)
{
    Info info;
    msg::Stat request("/", info);

    run(request);

    CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
    CHECK_EQUAL(Info::DIRECTORY, info.type);
}

TEST(Littlefs, StatReportsNameWithoutParentPath)
{
    msg::dir::Make make("docs");
    run(make);
    write("docs/a.txt", "xy");
    Info info;
    msg::Stat request("docs/a.txt", info);

    run(request);

    CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
    CHECK_EQUAL(2, info.size);
    CHECK_TRUE(info.getName() == "a.txt");
}

TEST(Littlefs, StatSeesFileSizeAfterAppend)
{
    write("a.txt", "abc");
    write("a.txt", "de", Flags::WRITE_ONLY | Flags::APPEND);
    Info info;
    msg::Stat request("a.txt", info);

    run(request);

    CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
    CHECK_EQUAL(5, info.size);
}

TEST(Littlefs, StatOfMissingEntryFails)
{
    Info info;
    msg::Stat request("missing", info);

    run(request);

    CHECK_EQUAL(msg::Status::NO_DIR_ENTRY, request.getStatus());
}

TEST(Littlefs, StatDoesNotTakeHandleSlots)
{
    write("a.txt", "x");
    Info info;

    for(size_t i = 0; i < SLOTS + 1; ++i)
    {
        msg::Stat request("a.txt", info);
        run(request);
        CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
    }

    auto first = open("a.txt", Flags::READ_ONLY);
    CHECK_EQUAL(0, first.serviceId);
}

TEST(Littlefs, StatRequestsAreAnsweredWithIoErrorWhenFilesystemIsNotMounted)
{
    mock::RamFlash brokenFlash;
    brokenFlash.failUnlock = true;
    task::LittlefsStatic<2, SLOTS> other(3, bus, brokenFlash, nullptr);
    other.initialize();
    Info info;
    msg::Stat request("a", info);
    request.sender = owner;

    other.receiveRequest(request);
    other.process();

    CHECK_EQUAL(1, bus.responded.size());
    CHECK_EQUAL(msg::Status::IO_ERROR, request.getStatus());
}

TEST(Littlefs, RenameFile)
{
    write("old.txt", "content");
    msg::Rename request("old.txt", "new.txt");

    run(request);

    CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
    msg::file::Open open("new.txt", Flags::READ_ONLY);
    run(open);
    CHECK_EQUAL(msg::Status::SUCCESS, open.getStatus());
    msg::file::Open openOld("old.txt", Flags::READ_ONLY);
    run(openOld);
    CHECK_EQUAL(msg::Status::NO_DIR_ENTRY, openOld.getStatus());
}

TEST(Littlefs, RenameDirectory)
{
    msg::dir::Make make("olddir");
    run(make);
    msg::Rename request("olddir", "newdir");

    run(request);

    CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
    auto dir = openDir("newdir");
    CHECK_EQUAL(2, dir.portId);
    msg::dir::Open openOld("olddir");
    run(openOld);
    CHECK_EQUAL(msg::Status::NO_DIR_ENTRY, openOld.getStatus());
}

TEST(Littlefs, RenameFileToNonExistentPath)
{
    write("a.txt", "x");
    msg::Rename request("a.txt", "subdir/b.txt");

    run(request);

    CHECK_EQUAL(msg::Status::NO_DIR_ENTRY, request.getStatus());
}

TEST(Littlefs, RenameMissingFileFails)
{
    msg::Rename request("missing.txt", "new.txt");

    run(request);

    CHECK_EQUAL(msg::Status::NO_DIR_ENTRY, request.getStatus());
}

TEST(Littlefs, RenameToExistingFileSucceeds)
{
    write("a.txt", "first");
    write("b.txt", "second");
    msg::Rename request("a.txt", "b.txt");

    run(request);

    CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
    auto file = open("b.txt", Flags::READ_ONLY);
    uint8_t buffer[16] = {};
    msg::file::Read readRequest(file, sizeof(buffer), etl::span<uint8_t>(buffer, sizeof(buffer)));
    run(readRequest);
    CHECK_EQUAL(msg::Status::SUCCESS, readRequest.getStatus());
    STRCMP_EQUAL("first", reinterpret_cast<const char*>(buffer));
}

TEST(Littlefs, RenamePreservesContent)
{
    write("original.txt", "Hello, World!");
    msg::Rename request("original.txt", "renamed.txt");

    run(request);

    CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
    auto file = open("renamed.txt", Flags::READ_ONLY);
    uint8_t buffer[32] = {};
    msg::file::Read readRequest(file, sizeof(buffer), etl::span<uint8_t>(buffer, sizeof(buffer)));
    run(readRequest);
    CHECK_EQUAL(msg::Status::SUCCESS, readRequest.getStatus());
    CHECK_EQUAL(13, readRequest.getOutputLength());
    STRCMP_EQUAL("Hello, World!", reinterpret_cast<const char*>(buffer));
}

TEST(Littlefs, RenameDirectoryWithContents)
{
    msg::dir::Make make("docs");
    run(make);
    write("docs/file.txt", "content");
    msg::Rename request("docs", "renamed_docs");

    run(request);

    CHECK_EQUAL(msg::Status::SUCCESS, request.getStatus());
    auto file = open("renamed_docs/file.txt", Flags::READ_ONLY);
    CHECK_EQUAL(2, file.portId);
}

TEST(Littlefs, RenameRequestsAreAnsweredWithIoErrorWhenFilesystemIsNotMounted)
{
    mock::RamFlash brokenFlash;
    brokenFlash.failUnlock = true;
    task::LittlefsStatic<2, SLOTS> other(3, bus, brokenFlash, nullptr);
    other.initialize();
    msg::Rename request("a", "b");
    request.sender = owner;

    other.receiveRequest(request);
    other.process();

    CHECK_EQUAL(1, bus.responded.size());
    CHECK_EQUAL(msg::Status::IO_ERROR, request.getStatus());
}

TEST_GROUP(LittlefsSpans)
{
    mock::FakeBus bus;
    mock::RamFlash flash;
    npos::kernel::ipc::Oid owner{2, 0};

    void run(task::Littlefs& filesystem, npos::kernel::ipc::Message& message)
    {
        message.sender = owner;
        filesystem.receiveRequest(message);
        filesystem.process();
    }
};

TEST(LittlefsSpans, WorksOverCallerOwnedBuffers)
{
    task::Littlefs::MessageQueue<4> queue;
    etl::array<task::Littlefs::File, 1> files;
    etl::array<task::Littlefs::Dir, 1> dirs;
    task::Littlefs filesystem(3, queue, bus, flash, nullptr, etl::span<task::Littlefs::File>(files),
                              etl::span<task::Littlefs::Dir>(dirs));
    filesystem.setId(2);
    filesystem.initialize();
    msg::file::Open first("a", Flags::WRITE_ONLY | Flags::CREATE);
    msg::file::Open second("b", Flags::WRITE_ONLY | Flags::CREATE);

    run(filesystem, first);
    run(filesystem, second);

    CHECK_EQUAL(msg::Status::SUCCESS, first.getStatus());
    CHECK_EQUAL(msg::Status::NO_MEMORY, second.getStatus());
}

TEST(LittlefsSpans, EmptySpansAnswerNoMemory)
{
    task::Littlefs::MessageQueue<4> queue;
    task::Littlefs filesystem(3, queue, bus, flash, nullptr, etl::span<task::Littlefs::File>(),
                              etl::span<task::Littlefs::Dir>());
    filesystem.setId(2);
    filesystem.initialize();
    msg::file::Open file("a", Flags::WRITE_ONLY | Flags::CREATE);
    msg::dir::Open dir("/");

    run(filesystem, file);
    run(filesystem, dir);

    CHECK_EQUAL(msg::Status::NO_MEMORY, file.getStatus());
    CHECK_EQUAL(msg::Status::NO_MEMORY, dir.getStatus());
}
