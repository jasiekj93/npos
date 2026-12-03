#pragma once

/**
 * @file Mv.hpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include <libnpos/mdlwr/console/utils/Transfer.hpp>

namespace npos::mdlwr::console::program
{
    // mv <source>... <destination> - move files and directories. An existing destination file is replaced.
    class Mv : public utils::Transfer
    {
    public:
        explicit Mv(Api& api);

    protected:
        bool directoriesAllowed() const override
        {
            return true;
        }

        npos::kernel::ipc::Message::Type send(bool directory, etl::string_view source, etl::string_view target) override;
    };
}
