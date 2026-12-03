#pragma once

/**
 * @file Copy.hpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include <etl/span.h>

#include <libnpos/mdlwr/fs/msg/file/Copy.hpp>
#include <libnpos/mdlwr/fs/service/Operation.hpp>
#include <libnpos/mdlwr/fs/utils/Path.hpp>

namespace npos::mdlwr::fs::service::file
{
    // Opens both files and moves the data from one to the other through the buffer.
    // An existing destination is overwritten.
    class Copy : public Operation<msg::file::Copy>
    {
    public:
        Copy(Api& api, etl::span<uint8_t> buffer);

    protected:
        ID begin(msg::file::Copy& request) override;

    private:
        enum : ID
        {
            OPENING_SOURCE = IDLE + 1,
            OPENING_DESTINATION,
            READING,
            WRITING,
            CLOSING,
            STATES
        };

        ID onSourceOpened(npos::sys::fs::msg::file::Open& response);
        ID onDestinationOpened(npos::sys::fs::msg::file::Open& response);
        ID onRead(npos::sys::fs::msg::file::Read& response);
        ID onWritten(npos::sys::fs::msg::file::Write& response);
        ID onClosed(npos::sys::fs::msg::file::Close& response);
        ID readNext();

        // Ends the operation with the status, but only after the opened files are closed.
        ID fail(msg::Status status);
        ID closeNext();

        etl::span<uint8_t> buffer;
        utils::Path source;
        utils::Path destination;
        kernel::ipc::Oid sourceFile = kernel::ipc::NULL_OID;
        kernel::ipc::Oid destinationFile = kernel::ipc::NULL_OID;
        size_t sourceFileSize = 0;
        size_t length = 0;
        msg::Status result = msg::Status::SUCCESS;

        State* states[STATES] = {};
        Idle idle;
        Await<Copy, npos::sys::fs::msg::file::Open, npos::sys::fs::msg::Type::FILE_OPEN> openingSource;
        Await<Copy, npos::sys::fs::msg::file::Open, npos::sys::fs::msg::Type::FILE_OPEN> openingDestination;
        Await<Copy, npos::sys::fs::msg::file::Read, npos::sys::fs::msg::Type::FILE_READ> reading;
        Await<Copy, npos::sys::fs::msg::file::Write, npos::sys::fs::msg::Type::FILE_WRITE> writing;
        Await<Copy, npos::sys::fs::msg::file::Close, npos::sys::fs::msg::Type::FILE_CLOSE> closing;
    };


    template<size_t BUFFER_SIZE>
    class CopyStatic : public Copy
    {
    public:
        CopyStatic(Api& api) 
            : Copy(api, staticBuffer) 
        {
        }

    private:
        etl::array<uint8_t, BUFFER_SIZE> staticBuffer;
    };
}
