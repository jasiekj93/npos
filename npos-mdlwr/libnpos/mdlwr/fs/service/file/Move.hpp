#pragma once

/**
 * @file Move.hpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include <libnpos/mdlwr/fs/msg/file/Move.hpp>
#include <libnpos/mdlwr/fs/service/Operation.hpp>
#include <libnpos/mdlwr/fs/utils/Path.hpp>

namespace npos::mdlwr::fs::service::file
{
    // Removes the destination when it exists and renames the source.
    class Move : public Operation<msg::file::Move>
    {
    public:
        explicit Move(Api& api);

    protected:
        ID begin(msg::file::Move& request) override;

    private:
        enum : ID
        {
            CHECKING_SOURCE = IDLE + 1,
            REMOVING_DESTINATION,
            RENAMING,
            STATES
        };

        ID onSourceChecked(npos::sys::fs::msg::Stat& response);
        ID onDestinationRemoved(npos::sys::fs::msg::file::Remove& response);
        ID onRenamed(npos::sys::fs::msg::Rename& response);

        utils::Path source;
        utils::Path destination;
        npos::sys::fs::Info info;

        State* states[STATES] = {};
        Idle idle;
        Await<Move, npos::sys::fs::msg::Stat, npos::sys::fs::msg::Type::STAT> checkingSource;
        Await<Move, npos::sys::fs::msg::file::Remove, npos::sys::fs::msg::Type::FILE_REMOVE> removingDestination;
        Await<Move, npos::sys::fs::msg::Rename, npos::sys::fs::msg::Type::RENAME> renaming;
    };
}
