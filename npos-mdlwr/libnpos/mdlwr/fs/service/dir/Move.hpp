#pragma once

/**
 * @file Move.hpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include <libnpos/mdlwr/fs/msg/dir/Move.hpp>
#include <libnpos/mdlwr/fs/service/Operation.hpp>
#include <libnpos/mdlwr/fs/utils/Path.hpp>
#include <libnpos/mdlwr/fs/utils/Status.hpp>

namespace npos::mdlwr::fs::service::dir
{
    // Moves a directory with everything inside by renaming it. The destination must not exist.
    class Move : public Operation<msg::dir::Move>
    {
    public:
        explicit Move(Api& api);

    protected:
        ID begin(msg::dir::Move& request) override;

    private:
        enum : ID
        {
            CHECKING_SOURCE = IDLE + 1,
            CHECKING_DESTINATION,
            RENAMING,
            STATES
        };

        ID onSourceChecked(npos::sys::fs::msg::Stat& response);
        ID onDestinationChecked(npos::sys::fs::msg::Stat& response);
        ID onRenamed(npos::sys::fs::msg::Rename& response);

        utils::Path source;
        utils::Path destination;
        npos::sys::fs::Info info;

        State* states[STATES] = {};
        Idle idle;
        Await<Move, npos::sys::fs::msg::Stat, npos::sys::fs::msg::Type::STAT> checkingSource;
        Await<Move, npos::sys::fs::msg::Stat, npos::sys::fs::msg::Type::STAT> checkingDestination;
        Await<Move, npos::sys::fs::msg::Rename, npos::sys::fs::msg::Type::RENAME> renaming;
    };
}
