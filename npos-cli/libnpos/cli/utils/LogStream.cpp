/**
 * @file LogStream.cpp
 * @author Adrian Szczepanski
 * @date 14-10-2026
 */

#include "LogStream.hpp"

#include <etl/to_string.h>

#include <libnpos/cli/msg/Syslog.hpp>

using namespace npos::cli;
using namespace npos::cli::utils;

LogStream::LogStream(kernel::ipc::Service& sender, kernel::ipc::Oid recipient, log::Level level)
    : level(level)
    , sender(sender)
    , recipient(recipient)
    , stream(buffer)
    , overflowFlag(false)
{
}

LogStream& LogStream::operator<<(etl::string_view str)
{
    if(overflowFlag)
        return *this;

    if(buffer.available() < str.size())
        overflowFlag = true;
    else
        stream << str;

    return *this;
}

LogStream& LogStream::operator<<(const char* str)
{
    return operator<<(etl::string_view(str));
}

LogStream& LogStream::operator<<(const etl::ivector<uint8_t>& vector)
{
    return operator<<(etl::span<const uint8_t>(vector.data(), vector.size()));
}

LogStream& LogStream::operator<<(const etl::span<const uint8_t>& span)
{
    if(overflowFlag)
        return *this;

    if(buffer.available() < span.size() * 2)
        overflowFlag = true;
    else
    {
        auto format = stream.get_format();
        for(auto byte : span)
        {
            stream  << etl::hex
                    << etl::setw(2)
                    << etl::setfill('0')
                    << (int)byte;
        }

        stream.set_format(format);
    }

    return *this;
}

LogStream& LogStream::operator<<(bool value)
{
    if(overflowFlag)
        return *this;

    if(buffer.available() < 5) // "true" or "false" length
        overflowFlag = true;
    else
    {
        auto format = stream.get_format();
        stream << etl::boolalpha << value;
        stream.set_format(format);
    }

    return *this;
}

LogStream& LogStream::operator<<(int value)
{
    etl::to_string(value, numberBuffer);
    return operator<<(numberBuffer);
}

LogStream& LogStream::operator<<(uint8_t value)
{
    if(overflowFlag)
        return *this;

    if(buffer.available() < 2)
        overflowFlag = true;
    else
    {
        auto format = stream.get_format();
        stream  << etl::hex
                << etl::setw(2)
                << etl::setfill('0')
                << (int)value;

        stream.set_format(format);
    }

    return *this;
}

LogStream& LogStream::operator<<(unsigned int value)
{
    etl::to_string(value, numberBuffer);
    return operator<<(numberBuffer);
}

LogStream& LogStream::operator<<(unsigned long value)
{
    etl::to_string(value, numberBuffer);
    return operator<<(numberBuffer);
}

LogStream& LogStream::operator<<(const etl::format_spec& format)
{
    if(overflowFlag)
        return *this;

    stream.set_format(format);
    return *this;
}

LogStream& LogStream::operator<<(const log::Endl&)
{
    msg::Syslog request(sender.getOid(), recipient, level, buffer, overflowFlag);
    sender.getApi().send(sender, request);

    buffer.clear();
    overflowFlag = false;
    return *this;
}
