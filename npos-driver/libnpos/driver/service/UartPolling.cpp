/**
 * @file UartPolling.cpp
 * @author Adrian Szczepanski
 * @date 02-10-2026
 */

#include "UartPolling.hpp"

using namespace npos;
using namespace npos::driver::service;

UartPolling::UartPolling(Api& api, hal::UartPolling& uart, etl::string_view name)
    : kernel::ipc::Service(api)
    , uart(uart)
    , name(name)
    , owner(kernel::ipc::NULL_OID)
{
}

void UartPolling::handleRequest(kernel::ipc::Message& message)
{
    if(message.type == sys::dev::msg::Type::TRANSCIEVER)
    {
        auto& request = static_cast<sys::dev::msg::Transciever&>(message);

        if(owner == kernel::ipc::NULL_OID)
            return getApi().respond(request.setStatus(sys::dev::msg::Transciever::Status::NOT_INITIALIZED));

        if(owner != request.sender)
            return getApi().respond(request.setStatus(sys::dev::msg::Transciever::Status::LOCKED));

        if(request.getOperation() == sys::dev::msg::Transciever::Operation::READ)
            return read(request);
        else if(request.getOperation() == sys::dev::msg::Transciever::Operation::WRITE)
            return write(request);
        else
            return handleUnknownRequest(message);
    }
    else if(message.type == sys::dev::msg::Type::OPEN)
        open(message);
    else if(message.type == sys::dev::msg::Type::CLOSE)
        close(message);
}

void UartPolling::handleResponse(kernel::ipc::Message&)
{
}

bool UartPolling::acceptsRequest(kernel::ipc::Message::Type type) const
{
    return (type == sys::dev::msg::Type::TRANSCIEVER or
            type == sys::dev::msg::Type::OPEN or
            type == sys::dev::msg::Type::CLOSE);
}

void UartPolling::read(sys::dev::msg::Transciever& request)
{
    auto buffer = request.getOutputBuffer();
    auto result = uart.receive(buffer.data(), request.getInputLength());
    auto status = (result == true ? sys::dev::msg::Transciever::Status::SUCCESS : sys::dev::msg::Transciever::Status::DEVICE_ERROR);

    getApi().respond(request.setStatus(status).setOutputLength(result ? request.getInputLength() : 0));
}

void UartPolling::write(sys::dev::msg::Transciever& request)
{
    auto buffer = request.getInputBuffer();
    auto result = uart.transmit(buffer.data(), buffer.size());
    auto status = (result == true ? sys::dev::msg::Transciever::Status::SUCCESS : sys::dev::msg::Transciever::Status::DEVICE_ERROR);

    getApi().respond(request.setStatus(status).setOutputLength(result ? request.getInputLength() : 0));
}

void UartPolling::open(kernel::ipc::Message& message)
{
    auto& request = static_cast<sys::dev::msg::Open&>(message);

    if(request.getName() != name)
        return;

    if(owner == request.sender)
        return api.respond(request.setStatus(sys::dev::msg::Open::Status::ALREADY_OPENED));

    if(owner != kernel::ipc::NULL_OID)
        return api.respond(request.setStatus(sys::dev::msg::Open::Status::LOCKED));

    auto status = sys::dev::msg::Open::Status::SUCCESS;

    if(not uart.init())
        status = sys::dev::msg::Open::Status::INIT_FAILURE;
    else
        owner = request.sender;

    api.respond(request.setStatus(status).setOpened(getOid()));
}

void UartPolling::close(kernel::ipc::Message& message)
{
    auto& request = static_cast<sys::dev::msg::Close&>(message);

    if(owner == kernel::ipc::NULL_OID)
        return api.respond(request.setStatus(sys::dev::msg::Close::Status::NOT_INITIALIZED));

    if(owner != message.sender)
        return api.respond(request.setStatus(sys::dev::msg::Close::Status::LOCKED));

    owner = kernel::ipc::NULL_OID;
    uart.deinit();
    api.respond(request.setStatus(sys::dev::msg::Close::Status::SUCCESS));
}
