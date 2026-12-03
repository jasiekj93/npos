/**
 * @file ApiLog.cpp
 * @author Adrian Szczepanski
 * @date 14-10-2026
 */

#include "Api.hpp"

namespace npos::sys::log::api
{
    kernel::ipc::Oid recipient = kernel::ipc::NULL_OID;

    LogStream syslog(kernel::ipc::Service& sender, Level level)
    {
        return LogStream(sender, recipient, level);
    }

    void registerName(kernel::ipc::Service& sender, etl::string_view name)
    {
        msg::RegisterName request(recipient, name);
        sender.getApi().send(sender, request);
    }
}
