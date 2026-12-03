#pragma once

/**
 * @file Read.hpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include <etl/span.h>

#include <libnpos/mdlwr/fs/msg/file/Read.hpp>
#include <libnpos/mdlwr/fs/service/Operation.hpp>
#include <libnpos/mdlwr/fs/utils/Path.hpp>

namespace npos::mdlwr::fs::service::file
{
    // Reads the whole file into the output buffer of the request, BUFFER_TOO_SMALL when it does not fit.
    class Read : public Operation<msg::file::Read>
    {
    public:
        explicit Read(Api& api);

    protected:
        ID begin(msg::file::Read& request) override;

    private:
        enum : ID
        {
            OPENING = IDLE + 1,
            READING,
            CLOSING,
            STATES
        };

        ID onOpened(npos::sys::fs::msg::file::Open& response);
        ID onRead(npos::sys::fs::msg::file::Read& response);
        ID onClosed(npos::sys::fs::msg::file::Close& response);
        ID readNext();
        ID close(msg::Status status);
        ID respond(msg::Status status);

        utils::Path path;
        etl::span<uint8_t> output;
        kernel::ipc::Oid file = kernel::ipc::NULL_OID;
        size_t size = 0;
        size_t total = 0;
        msg::Status result = msg::Status::SUCCESS;

        State* states[STATES] = {};
        Idle idle;
        Await<Read, npos::sys::fs::msg::file::Open, npos::sys::fs::msg::Type::FILE_OPEN> opening;
        Await<Read, npos::sys::fs::msg::file::Read, npos::sys::fs::msg::Type::FILE_READ> reading;
        Await<Read, npos::sys::fs::msg::file::Close, npos::sys::fs::msg::Type::FILE_CLOSE> closing;
    };
}
