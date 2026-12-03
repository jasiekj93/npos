/**
 * @file Littlefs.cpp
 * @author Adrian Szczepanski
 * @date 12-10-2026
 */

#include "Littlefs.hpp"

#include <cstring>

namespace npos::littlefs::task
{
    namespace msg = sys::fs::msg;
    using sys::fs::Info;

    Littlefs::Littlefs(Priority priority, MessageQueueInt& messageQueue, kernel::ipc::Bus& bus, hal::Flash& flash,
        hal::ICache* icache, etl::span<File> files, etl::span<Dir> dirs)
        : kernel::nps::Task(priority)
        , messageQueue(messageQueue)
        , bus(bus)
        , flash(flash)
        , icache(icache)
        , files(files)
        , dirs(dirs)
    {
    }

    bool Littlefs::accepts(kernel::ipc::Message::Type type) const
    {
        switch (type)
        {
        case msg::Type::FILE_OPEN:
        case msg::Type::FILE_CLOSE:
        case msg::Type::FILE_READ:
        case msg::Type::FILE_WRITE:
        case msg::Type::FILE_REMOVE:
        case msg::Type::DIR_OPEN:
        case msg::Type::DIR_CLOSE:
        case msg::Type::DIR_READ:
        case msg::Type::DIR_MAKE:
        case msg::Type::DIR_REMOVE:
        case msg::Type::STAT:
        case msg::Type::RENAME:
            return true;
        default:
            return false;
        }
    }

    void Littlefs::receiveRequest(const kernel::ipc::Message& message)
    {
        if(messageQueue.full())
            return bus.release(const_cast<kernel::ipc::Message*>(&message));

        messageQueue.push(const_cast<kernel::ipc::Message*>(&message));
    }

    void Littlefs::receiveResponse(const kernel::ipc::Message& message)
    {
        bus.release(const_cast<kernel::ipc::Message*>(&message));
    }

    void Littlefs::handleUnknownRequest(kernel::ipc::Message& message)
    {
        message.output.status = kernel::ipc::Message::STATUS_MESSAGE_NOT_SUPPORTED;
        bus.respond(message);
    }

    void Littlefs::initialize()
    {
        for (auto& file : files)
            file.owner = kernel::ipc::NULL_OID;

        for (auto& dir : dirs)
            dir.owner = kernel::ipc::NULL_OID;

        config.read = [](const struct lfs_config *c, lfs_block_t block, lfs_off_t off, void *buffer, lfs_size_t size) -> int
        {
            auto fs = reinterpret_cast<Littlefs*>(c->context);
            return fs->readDisk(block, off, buffer, size);
        };

        config.prog = [](const struct lfs_config *c, lfs_block_t block, lfs_off_t off, const void *buffer, lfs_size_t size) -> int
        {
            auto fs = reinterpret_cast<Littlefs*>(c->context);
            return fs->programDisk(block, off, buffer, size);
        };

        config.erase = [](const struct lfs_config *c, lfs_block_t block) -> int
        {
            auto fs = reinterpret_cast<Littlefs*>(c->context);
            return fs->eraseDisk(block);
        };

        config.sync = [](const struct lfs_config *c) -> int
        {
            auto fs = reinterpret_cast<Littlefs*>(c->context);
            return fs->syncDisk();
        };

        config.read_size = READ_SIZE;
        config.prog_size = flash.getProgramSize();
        config.block_size = flash.getBlockSize();
        config.block_count = flash.getBlockCount();
        config.cache_size = READ_SIZE;
        config.lookahead_size = READ_SIZE;
        config.block_cycles = flash.getBlockCycles();
        config.context = this;

        if(icache != nullptr)
            icache->init();

        mounted = lfs_mount(&filesystem, &config) >= 0;

        if(not mounted and lfs_format(&filesystem, &config) >= 0)
            mounted = lfs_mount(&filesystem, &config) >= 0;
    }

    bool Littlefs::isReady() const
    {
        return not messageQueue.empty();
    }

    void Littlefs::process()
    {
        if(messageQueue.empty())
            return;

        auto message = messageQueue.front();
        handle(*message);
        messageQueue.pop();
        bus.release(message);
    }

    int Littlefs::readDisk(lfs_block_t block, lfs_off_t off, void* buffer, lfs_size_t size)
    {
        size_t address = flash.getStartAddress() + (block * flash.getBlockSize()) + off;
        flash.read(address, static_cast<uint8_t*>(buffer), size);
        return LFS_ERR_OK;
    }

    int Littlefs::programDisk(lfs_block_t block, lfs_off_t off, const void* buff, lfs_size_t size)
    {
        size_t address = flash.getStartAddress() + (block * flash.getBlockSize()) + off;
        auto buffer = reinterpret_cast<const uint8_t*>(buff);

        if(icache != nullptr)
            if(not icache->disable())
                return LFS_ERR_IO;

        if(not flash.unlock())
            return LFS_ERR_IO;

        for(size_t i = 0; i < size; i += flash.getProgramSize())
        {
            if(not flash.waitForLastOperation(0x10000))
            {
                flash.lock();
                return LFS_ERR_IO;
            }

            if(not flash.program(address, buffer))
            {
                flash.lock();
                return LFS_ERR_IO;
            }

            address += flash.getProgramSize();
            buffer += flash.getProgramSize();
        }

        if(not flash.lock())
            return LFS_ERR_IO;

        if(icache != nullptr)
            if(not icache->enable())
                return LFS_ERR_IO;

        return LFS_ERR_OK;
    }

    int Littlefs::eraseDisk(lfs_block_t block)
    {
        if (not flash.unlock())
            return LFS_ERR_IO;

        if(not flash.eraseBlocks(block, 1))
        {
            flash.lock();
            return LFS_ERR_IO;
        }

        if(not flash.lock())
            return LFS_ERR_IO;

        return LFS_ERR_OK;
    }

    int Littlefs::syncDisk()
    {
        if(not flash.waitForLastOperation(0x10000))
        {
            flash.lock();
            return LFS_ERR_IO;
        }
        return LFS_ERR_OK;
    }

    void Littlefs::handle(kernel::ipc::Message& message)
    {
        if(not mounted and accepts(message.type))
        {
            message.output.status = static_cast<kernel::ipc::Message::Status>(msg::Status::IO_ERROR);
            return bus.respond(message);
        }

        switch(message.type)
        {
        case msg::Type::FILE_OPEN:
            return fileOpen(static_cast<msg::file::Open&>(message));
        case msg::Type::FILE_CLOSE:
            return fileClose(static_cast<msg::file::Close&>(message));
        case msg::Type::FILE_READ:
            return fileRead(static_cast<msg::file::Read&>(message));
        case msg::Type::FILE_WRITE:
            return fileWrite(static_cast<msg::file::Write&>(message));
        case msg::Type::DIR_OPEN:
            return dirOpen(static_cast<msg::dir::Open&>(message));
        case msg::Type::DIR_CLOSE:
            return dirClose(static_cast<msg::dir::Close&>(message));
        case msg::Type::DIR_READ:
            return dirRead(static_cast<msg::dir::Read&>(message));
        case msg::Type::DIR_MAKE:
            return dirMake(static_cast<msg::dir::Make&>(message));
        case msg::Type::FILE_REMOVE:
            return fileRemove(static_cast<msg::file::Remove&>(message));
        case msg::Type::DIR_REMOVE:
            return dirRemove(static_cast<msg::dir::Remove&>(message));
        case msg::Type::STAT:
            return stat(static_cast<msg::Stat&>(message));
        case msg::Type::RENAME:
            return rename(static_cast<msg::Rename&>(message));
        default:
            return handleUnknownRequest(message);
        }
    }

    void Littlefs::fileOpen(msg::file::Open& request)
    {
        for(size_t i = 0; i < files.size(); i++)
        {
            if(files[i].owner == kernel::ipc::NULL_OID)
            {
                auto result = lfs_file_open(&filesystem, &files[i].handle,
                    request.getPath().data(), static_cast<int>(request.getFlags()));

                if(result == LFS_ERR_OK)
                {
                    files[i].owner = request.sender;
                    request.setOpened(kernel::ipc::Oid{ getId(), static_cast<kernel::ipc::ServiceId>(i) });
                    auto size = lfs_file_size(&filesystem, &files[i].handle);
                    request.setSize(size < 0 ? 0 : static_cast<size_t>(size));
                }

                return bus.respond(request.setStatus(fromLfsStatus(result)));
            }
        }

        bus.respond(request.setStatus(msg::Status::NO_MEMORY));
    }

    void Littlefs::dirOpen(msg::dir::Open& request)
    {
        for(size_t i = 0; i < dirs.size(); i++)
        {
            if(dirs[i].owner == kernel::ipc::NULL_OID)
            {
                auto result = lfs_dir_open(&filesystem, &dirs[i].handle, request.getPath().data());

                if(result == LFS_ERR_OK)
                {
                    dirs[i].owner = request.sender;
                    request.setOpened(kernel::ipc::Oid{ getId(), static_cast<kernel::ipc::ServiceId>(i) });
                }

                return bus.respond(request.setStatus(fromLfsStatus(result)));
            }
        }

        bus.respond(request.setStatus(msg::Status::NO_MEMORY));
    }

    void Littlefs::dirMake(msg::dir::Make& request)
    {
        bus.respond(request.setStatus(fromLfsStatus(lfs_mkdir(&filesystem, request.getPath().data()))));
    }

    void Littlefs::dirRemove(msg::dir::Remove& request)
    {
        bus.respond(request.setStatus(remove(request.getPath().data(), LFS_TYPE_DIR)));
    }

    void Littlefs::fileRemove(msg::file::Remove& request)
    {
        bus.respond(request.setStatus(remove(request.getPath().data(), LFS_TYPE_REG)));
    }

    msg::Status Littlefs::remove(const char* path, uint8_t expectedType)
    {
        lfs_info info;
        auto result = lfs_stat(&filesystem, path, &info);

        if(result == LFS_ERR_OK)
        {
            if(info.type != expectedType)
                return expectedType == LFS_TYPE_DIR ? msg::Status::NOT_A_DIRECTORY : msg::Status::IS_A_DIRECTORY;

            result = lfs_remove(&filesystem, path);
        }

        return fromLfsStatus(result);
    }

    void Littlefs::stat(msg::Stat& request)
    {
        lfs_info info;
        auto result = lfs_stat(&filesystem, request.getPath().data(), &info);

        if(result != LFS_ERR_OK)
            return bus.respond(request.setStatus(fromLfsStatus(result)));

        auto& entry = request.getEntry();
        entry.type = (info.type == LFS_TYPE_DIR) ? Info::DIRECTORY : Info::FILE;
        entry.size = info.size;
        std::strncpy(entry.name, info.name, sizeof(entry.name) - 1);
        entry.name[sizeof(entry.name) - 1] = '\0';

        bus.respond(request.setStatus(msg::Status::SUCCESS));
    }

    void Littlefs::rename(msg::Rename& request)
    {
        auto result = lfs_rename(&filesystem, request.getOldPath().data(), request.getNewPath().data());
        bus.respond(request.setStatus(fromLfsStatus(result)));
    }

    void Littlefs::dirClose(msg::dir::Close& request)
    {
        if(request.getDir().serviceId >= dirs.size() or
            dirs[request.getDir().serviceId].owner == kernel::ipc::NULL_OID)
        {
            return bus.respond(request.setStatus(msg::Status::BAD_FILE_NUMBER));
        }

        auto& dir = dirs[request.getDir().serviceId];

        if(dir.owner != request.sender)
            return bus.respond(request.setStatus(msg::Status::LOCKED));

        auto result = lfs_dir_close(&filesystem, &dir.handle);

        if(result == LFS_ERR_OK)
            dir.owner = kernel::ipc::NULL_OID;

        bus.respond(request.setStatus(fromLfsStatus(result)));
    }

    void Littlefs::dirRead(msg::dir::Read& request)
    {
        if(request.getDir().serviceId >= dirs.size() or
            dirs[request.getDir().serviceId].owner == kernel::ipc::NULL_OID)
        {
            return bus.respond(request.setStatus(msg::Status::BAD_FILE_NUMBER));
        }

        auto& dir = dirs[request.getDir().serviceId];

        if(dir.owner != request.sender)
            return bus.respond(request.setStatus(msg::Status::LOCKED));

        auto& entry = request.getEntry();
        lfs_info info;
        int result;

        // "." and ".." are not reported.
        do
        {
            result = lfs_dir_read(&filesystem, &dir.handle, &info);
        }
        while(result > 0 and (std::strcmp(info.name, ".") == 0 or std::strcmp(info.name, "..") == 0));

        if(result < 0)
            return bus.respond(request.setStatus(fromLfsStatus(result)));

        if(result == 0)
            return bus.respond(request.setStatus(msg::Status::END_OF_DIRECTORY));

        entry.type = (info.type == LFS_TYPE_DIR) ? Info::DIRECTORY : Info::FILE;
        entry.size = info.size;
        std::strncpy(entry.name, info.name, sizeof(entry.name) - 1);
        entry.name[sizeof(entry.name) - 1] = '\0';

        bus.respond(request.setStatus(msg::Status::SUCCESS));
    }

    void Littlefs::fileClose(msg::file::Close& request)
    {
        if(request.getFile().serviceId >= files.size() or
            files[request.getFile().serviceId].owner == kernel::ipc::NULL_OID)
        {
            return bus.respond(request.setStatus(msg::Status::BAD_FILE_NUMBER));
        }

        auto& file = files[request.getFile().serviceId];

        if(file.owner != request.sender)
            return bus.respond(request.setStatus(msg::Status::LOCKED));

        auto result = lfs_file_close(&filesystem, &file.handle);

        if(result == LFS_ERR_OK)
            file.owner = kernel::ipc::NULL_OID;

        bus.respond(request.setStatus(fromLfsStatus(result)));
    }

    void Littlefs::fileRead(msg::file::Read& request)
    {
        if(request.getFile().serviceId >= files.size() or
            files[request.getFile().serviceId].owner == kernel::ipc::NULL_OID)
        {
            return bus.respond(request.setStatus(msg::Status::BAD_FILE_NUMBER));
        }

        auto& file = files[request.getFile().serviceId];

        if(file.owner != request.sender)
            return bus.respond(request.setStatus(msg::Status::LOCKED));

        auto result = lfs_file_read(&filesystem, &file.handle, request.getBuffer().data(), request.getBuffer().size());

        if(result >= 0)
            bus.respond(request.setOutputLength(static_cast<kernel::ipc::Message::Input::ReadWrite::Length>(result)).setStatus(msg::Status::SUCCESS));
        else
            bus.respond(request.setStatus(fromLfsStatus(result)));
    }

    void Littlefs::fileWrite(msg::file::Write& request)
    {
        if(request.getFile().serviceId >= files.size() or
            files[request.getFile().serviceId].owner == kernel::ipc::NULL_OID)
        {
            return bus.respond(request.setStatus(msg::Status::BAD_FILE_NUMBER));
        }

        auto& file = files[request.getFile().serviceId];

        if(file.owner != request.sender)
            return bus.respond(request.setStatus(msg::Status::LOCKED));

        auto result = lfs_file_write(&filesystem, &file.handle, request.getBuffer().data(), request.getBuffer().size());

        if(result >= 0)
            bus.respond(request.setOutputLength(static_cast<kernel::ipc::Message::Input::ReadWrite::Length>(result)).setStatus(msg::Status::SUCCESS));
        else
            bus.respond(request.setStatus(fromLfsStatus(result)));
    }

    msg::Status Littlefs::fromLfsStatus(int status)
    {
        switch(status)
        {
            case LFS_ERR_OK: return msg::Status::SUCCESS;
            case LFS_ERR_IO: return msg::Status::IO_ERROR;
            case LFS_ERR_CORRUPT: return msg::Status::CORRUPTED;
            case LFS_ERR_NOENT: return msg::Status::NO_DIR_ENTRY;
            case LFS_ERR_EXIST: return msg::Status::ENTRY_EXISTS;
            case LFS_ERR_NOTDIR: return msg::Status::NOT_A_DIRECTORY;
            case LFS_ERR_ISDIR: return msg::Status::IS_A_DIRECTORY;
            case LFS_ERR_NOTEMPTY: return msg::Status::DIRECTORY_NOT_EMPTY;
            case LFS_ERR_BADF: return msg::Status::BAD_FILE_NUMBER;
            case LFS_ERR_FBIG: return msg::Status::FILE_TOO_LARGE;
            case LFS_ERR_INVAL: return msg::Status::INVALID_PARAMETER;
            case LFS_ERR_NOSPC: return msg::Status::NO_SPACE_LEFT;
            case LFS_ERR_NOMEM: return msg::Status::NO_MEMORY;
            case LFS_ERR_NOATTR: return msg::Status::NO_ATTRIBUTE;
            case LFS_ERR_NAMETOOLONG: return msg::Status::NAME_TOO_LONG;
            default: return msg::Status::UNKNOWN_ERROR;
        }
    }
}
