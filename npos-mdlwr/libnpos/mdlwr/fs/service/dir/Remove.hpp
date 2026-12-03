#pragma once

/**
 * @file Remove.hpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include <libnpos/mdlwr/fs/msg/dir/Remove.hpp>
#include <libnpos/mdlwr/fs/service/Operation.hpp>
#include <libnpos/mdlwr/fs/utils/Path.hpp>
#include <libnpos/mdlwr/fs/utils/Status.hpp>

namespace npos::mdlwr::fs::service::dir
{
    // Removes a directory together with everything inside. The filesystem removes only empty directories,
    // so the content goes first: the directory is opened, its first entry read and the directory closed again
    // before the entry is removed (or entered, when it is a directory). Only one directory is opened at a time
    // and the only memory of the traversal is the path.
    class Remove : public Operation<msg::dir::Remove>
    {
    public:
        explicit Remove(Api& api);

    protected:
        ID begin(msg::dir::Remove& request) override;

    private:
        enum : ID
        {
            OPENING = IDLE + 1,
            READING,
            CLOSING,
            REMOVING_FILE,
            REMOVING_DIRECTORY,
            STATES
        };

        enum class After
        {
            REMOVE_ENTRY,
            REMOVE_DIRECTORY,
            FAIL
        };

        ID onOpened(npos::sys::fs::msg::dir::Open& response);
        ID onRead(npos::sys::fs::msg::dir::Read& response);
        ID onClosed(npos::sys::fs::msg::dir::Close& response);
        ID onFileRemoved(npos::sys::fs::msg::file::Remove& response);
        ID onDirectoryRemoved(npos::sys::fs::msg::dir::Remove& response);

        ID open();
        ID close(After next);

        utils::Path path;
        npos::sys::fs::Info entry;
        kernel::ipc::Oid directory = kernel::ipc::NULL_OID;
        size_t depth = 0;
        After after = After::FAIL;
        msg::Status result = msg::Status::SUCCESS;

        State* states[STATES] = {};
        Idle idle;
        Await<Remove, npos::sys::fs::msg::dir::Open, npos::sys::fs::msg::Type::DIR_OPEN> opening;
        Await<Remove, npos::sys::fs::msg::dir::Read, npos::sys::fs::msg::Type::DIR_READ> reading;
        Await<Remove, npos::sys::fs::msg::dir::Close, npos::sys::fs::msg::Type::DIR_CLOSE> closing;
        Await<Remove, npos::sys::fs::msg::file::Remove, npos::sys::fs::msg::Type::FILE_REMOVE> removingFile;
        Await<Remove, npos::sys::fs::msg::dir::Remove, npos::sys::fs::msg::Type::DIR_REMOVE> removingDirectory;
    };
}
