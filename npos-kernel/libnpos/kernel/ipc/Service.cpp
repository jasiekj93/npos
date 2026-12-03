/**
 * @file Service.cpp
 * @author Adrian Szczepanski
 * @date 29-09-2026
 */

#include "Service.hpp"

using namespace npos::kernel::ipc;

void Service::handleUnknownRequest(Message& message)
{
    message.output.status = Message::STATUS_MESSAGE_NOT_SUPPORTED;
    api.respond(message);
}
