#pragma once

/**
 * @file Status.hpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include <libnpos/sys/fs/msg/Status.hpp>
#include <libnpos/mdlwr/fs/msg/Status.hpp>

namespace npos::mdlwr::fs::utils
{
    // NO_DIR_ENTRY does not tell whether a file or a directory is missing, so the caller chooses `notFound`.
    msg::Status fromFsStatus(npos::sys::fs::msg::Status status, msg::Status notFound);
}
