/**
 * @file Path.cpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include "Path.hpp"

namespace npos::mdlwr::fs::utils
{
    bool assign(Path& path, etl::string_view text)
    {
        if(text.empty() or text.size() > path.capacity())
            return false;

        path.assign(text.data(), text.size());
        return true;
    }

    bool append(Path& path, etl::string_view name)
    {
        auto separator = (path.back() == '/') ? 0 : 1;

        if(path.size() + separator + name.size() > path.capacity())
            return false;

        if(separator)
            path.push_back('/');

        path.append(name.data(), name.size());
        return true;
    }

    void removeLast(Path& path)
    {
        auto last = path.rfind('/');

        if(last != Path::npos)
            path.resize(last == 0 ? 1 : last);
    }

    bool isInside(etl::string_view directory, etl::string_view path)
    {
        if(path.size() <= directory.size() or path.substr(0, directory.size()) != directory)
            return false;

        return directory.back() == '/' or path[directory.size()] == '/';
    }
}
