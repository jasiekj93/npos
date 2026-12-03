#pragma once

/**
 * @file Copy.hpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include <etl/array.h>

#include <libnpos/mdlwr/fs/Api.hpp>
#include <libnpos/mdlwr/fs/service/Operation.hpp>
#include <libnpos/mdlwr/fs/utils/Path.hpp>
#include <libnpos/mdlwr/fs/utils/Status.hpp>

namespace npos::mdlwr::fs::service::dir
{
    class Copy : public Operation<msg::dir::Copy>
    {
    public:
        static constexpr size_t MAX_DEPTH = 16;

        explicit Copy(Api& api);

    protected:
        ID begin(msg::dir::Copy& request) override;

    private:
        enum : ID
        {
            CHECKING_SOURCE = IDLE + 1,
            CHECKING_DESTINATION,
            MAKING,
            OPENING,
            READING,
            COPYING,
            CLOSING,
            STATES
        };

        // What happens when the opened directory is closed.
        enum class After
        {
            ENTER_ENTRY,
            LEAVE,
            FAIL
        };

        ID onSourceChecked(npos::sys::fs::msg::Stat& response);
        ID onDestinationChecked(npos::sys::fs::msg::Stat& response);
        ID onMade(npos::sys::fs::msg::dir::Make& response);
        ID onOpened(npos::sys::fs::msg::dir::Open& response);
        ID onRead(npos::sys::fs::msg::dir::Read& response);
        ID onFileCopied(msg::file::Copy& response);
        ID onClosed(npos::sys::fs::msg::dir::Close& response);

        ID make();
        ID open();
        ID readNext();
        ID close(After next);

        // Ends the operation with the status, but only after the opened directory is closed.
        ID fail(msg::Status status);

        utils::Path source;
        utils::Path destination;
        npos::sys::fs::Info info;
        kernel::ipc::Oid fileCopy = kernel::ipc::NULL_OID;
        kernel::ipc::Oid directory = kernel::ipc::NULL_OID;
        etl::array<uint16_t, MAX_DEPTH> position = {};
        size_t depth = 0;
        size_t skipped = 0;
        size_t sourceLength = 0;
        size_t destinationLength = 0;
        After after = After::FAIL;
        msg::Status result = msg::Status::SUCCESS;

        State* states[STATES] = {};
        Idle idle;
        Await<Copy, npos::sys::fs::msg::Stat, npos::sys::fs::msg::Type::STAT> checkingSource;
        Await<Copy, npos::sys::fs::msg::Stat, npos::sys::fs::msg::Type::STAT> checkingDestination;
        Await<Copy, npos::sys::fs::msg::dir::Make, npos::sys::fs::msg::Type::DIR_MAKE> making;
        Await<Copy, npos::sys::fs::msg::dir::Open, npos::sys::fs::msg::Type::DIR_OPEN> opening;
        Await<Copy, npos::sys::fs::msg::dir::Read, npos::sys::fs::msg::Type::DIR_READ> reading;
        Await<Copy, msg::file::Copy, msg::Type::FILE_COPY> copying;
        Await<Copy, npos::sys::fs::msg::dir::Close, npos::sys::fs::msg::Type::DIR_CLOSE> closing;
    };
}
