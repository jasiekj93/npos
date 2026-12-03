#pragma once

/**
 * @file Text.hpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include <libnpos/mdlwr/dev/msg/FileHash.hpp>
#include <libnpos/mdlwr/fs/msg/Status.hpp>

namespace npos::mdlwr::console::utils::text
{
    const char* describe(mdlwr::fs::msg::Status status);

    const char* describe(mdlwr::dev::msg::FileHash::Status status);
}
