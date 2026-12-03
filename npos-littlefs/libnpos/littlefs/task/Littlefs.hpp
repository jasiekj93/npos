#pragma once

/**
 * @file Littlefs.hpp
 * @author Adrian Szczepanski
 * @date 12-10-2026
 */

#include <etl/array.h>
#include <etl/queue.h>
#include <etl/span.h>

#include <liblittlefs/lfs.h>

#include <libnpos/kernel/nps/Task.hpp>
#include <libnpos/kernel/ipc/Port.hpp>
#include <libnpos/kernel/ipc/Bus.hpp>

#include <libnpos/sys/fs/Api.hpp>
#include <libnpos/littlefs/hal/Flash.hpp>
#include <libnpos/littlefs/hal/ICache.hpp>

namespace npos::littlefs::task
{
    // Filesystem task over a flash device. Open files and directories live in the buffers given in the constructor.
    class Littlefs : public kernel::nps::Task, public kernel::ipc::Port
    {
    public:
        static constexpr size_t READ_SIZE = 256;

        struct File
        {
            lfs_file_t handle;
            kernel::ipc::Oid owner;
        };

        struct Dir
        {
            lfs_dir_t handle;
            kernel::ipc::Oid owner;
        };

        using MessageQueueInt = etl::iqueue<kernel::ipc::Message*>;

        template<size_t M>
        using MessageQueue = etl::queue<kernel::ipc::Message*, M>;

        Littlefs(Priority priority, MessageQueueInt& messageQueue, kernel::ipc::Bus& bus, hal::Flash& flash,
            hal::ICache* icache, etl::span<File> files, etl::span<Dir> dirs);

        //Port
        bool accepts(kernel::ipc::Message::Type type) const override;
        void receiveRequest(const kernel::ipc::Message& message) override;
        // The filesystem sends no requests, so there is nothing to answer.
        void receiveResponse(const kernel::ipc::Message& message) override;
        void handleUnknownRequest(kernel::ipc::Message& message) override;

        //nps::Task
        void initialize() override;
        bool isReady() const override;
        void process() override;

        //Littlefs disk operations
        int readDisk(lfs_block_t block, lfs_off_t off, void* buffer, lfs_size_t size);
        int programDisk(lfs_block_t block, lfs_off_t off, const void* buff, lfs_size_t size);
        int eraseDisk(lfs_block_t block);
        int syncDisk();

    protected:
        void handle(kernel::ipc::Message& message);

        void fileOpen(sys::fs::msg::file::Open& request);
        void fileClose(sys::fs::msg::file::Close& request);
        void fileRead(sys::fs::msg::file::Read& request);
        void fileWrite(sys::fs::msg::file::Write& request);
        void fileRemove(sys::fs::msg::file::Remove& request);

        void dirOpen(sys::fs::msg::dir::Open& request);
        void dirClose(sys::fs::msg::dir::Close& request);
        void dirRead(sys::fs::msg::dir::Read& request);
        void dirMake(sys::fs::msg::dir::Make& request);
        void dirRemove(sys::fs::msg::dir::Remove& request);

        // Describes a file or a directory without opening it. The path must be null terminated.
        void stat(sys::fs::msg::Stat& request);
        void rename(sys::fs::msg::Rename& request);

        // lfs_remove accepts both types, so the type is checked first. The path must be null terminated.
        sys::fs::msg::Status remove(const char* path, uint8_t expectedType);
        sys::fs::msg::Status fromLfsStatus(int status);

    private:
        MessageQueueInt& messageQueue;
        kernel::ipc::Bus& bus;
        hal::Flash& flash;
        hal::ICache* icache;
        etl::span<File> files;
        etl::span<Dir> dirs;
        lfs_t filesystem{};
        lfs_config config{};
        bool mounted = false;
    };

    namespace detail
    {
        // Constructed before the Littlefs base, so its buffers are ready when the base gets them.
        template<size_t MESSAGE_SIZE, size_t FILES>
        struct LittlefsStorage
        {
            Littlefs::MessageQueue<MESSAGE_SIZE> messageQueueStatic;
            etl::array<Littlefs::File, FILES> filesStatic;
            etl::array<Littlefs::Dir, FILES> dirsStatic;
        };
    }

    template<size_t MESSAGE_SIZE, size_t FILES>
    class LittlefsStatic : private detail::LittlefsStorage<MESSAGE_SIZE, FILES>, public Littlefs
    {
    public:
        LittlefsStatic(Priority priority, kernel::ipc::Bus& bus, hal::Flash& flash, hal::ICache* icache)
            : Littlefs(priority, this->messageQueueStatic, bus, flash, icache,
                etl::span<File>(this->filesStatic), etl::span<Dir>(this->dirsStatic))
        {
        }
    };
}
