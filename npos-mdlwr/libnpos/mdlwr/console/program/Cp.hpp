#pragma once

/**
 * @file Cp.hpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include <libnpos/mdlwr/console/utils/Transfer.hpp>

namespace npos::mdlwr::console::program
{
    // cp [-r] <source>... <destination> - copy files, and directories with -r (or -R).
    class Cp : public utils::Transfer
    {
    public:
        explicit Cp(Api& api);

    protected:
        bool directoriesAllowed() const override
        {
            return recursive;
        }

        npos::kernel::ipc::Message::Type send(bool directory, etl::string_view source, etl::string_view target) override;
    };
}
