#pragma once

/**
 * @file Write.hpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include <etl/span.h>

#include <libnpos/mdlwr/fs/msg/file/Write.hpp>
#include <libnpos/mdlwr/fs/service/Operation.hpp>
#include <libnpos/mdlwr/fs/utils/Path.hpp>

namespace npos::mdlwr::fs::service::file
{
    // Writes the whole input of the request to the file. The file is created when it does not exist,
    // an existing one is truncated or, for an appending request, written at the end.
    class Write : public Operation<msg::file::Write>
    {
    public:
        explicit Write(Api& api);

    protected:
        ID begin(msg::file::Write& request) override;

    private:
        enum : ID
        {
            OPENING = IDLE + 1,
            WRITING,
            CLOSING,
            STATES
        };

        ID onOpened(npos::sys::fs::msg::file::Open& response);
        ID onWritten(npos::sys::fs::msg::file::Write& response);
        ID onClosed(npos::sys::fs::msg::file::Close& response);
        ID writeNext();
        ID close(msg::Status status);

        utils::Path path;
        etl::span<const uint8_t> input;
        kernel::ipc::Oid file = kernel::ipc::NULL_OID;
        size_t written = 0;
        msg::Status result = msg::Status::SUCCESS;

        State* states[STATES] = {};
        Idle idle;
        Await<Write, npos::sys::fs::msg::file::Open, npos::sys::fs::msg::Type::FILE_OPEN> opening;
        Await<Write, npos::sys::fs::msg::file::Write, npos::sys::fs::msg::Type::FILE_WRITE> writing;
        Await<Write, npos::sys::fs::msg::file::Close, npos::sys::fs::msg::Type::FILE_CLOSE> closing;
    };
}
