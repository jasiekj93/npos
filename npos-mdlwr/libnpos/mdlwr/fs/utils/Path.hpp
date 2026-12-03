#pragma once

/**
 * @file Path.hpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include <etl/string.h>
#include <etl/string_view.h>

namespace npos::mdlwr::fs::utils
{
    static constexpr size_t MAX_PATH = 64;

    using Path = etl::string<MAX_PATH>;

    // The filesystem needs null terminated paths, which the string_view of a message does not guarantee.
    inline etl::string_view view(const Path& path)
    {
        return etl::string_view(path.c_str(), path.size());
    }

    // False when the text is empty or longer than MAX_PATH.
    bool assign(Path& path, etl::string_view text);

    // Adds one more segment to the path; false when it would not fit.
    bool append(Path& path, etl::string_view name);

    // Cuts the last segment off the path.
    void removeLast(Path& path);

    // True when `path` lies somewhere under `directory`.
    bool isInside(etl::string_view directory, etl::string_view path);
}
