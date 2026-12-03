/**
 * @file UartInterrupt.cpp
 * @author Adrian Szczepanski
 * @date 02-10-2026
 */

#include "UartInterrupt.hpp"

using namespace npos;
using namespace npos::driver::service;

UartInterrupt::UartInterrupt(Api& api, InterruptQueueInt& interruptQueue, hal::UartInterrupt& uart, etl::string_view name)
    : InterruptService(api, interruptQueue, uart)
    , uart(uart)
    , name(name)
    , readRequest(*this)
    , writeRequest(*this)
    , owner(kernel::ipc::NULL_OID)
{
}

void UartInterrupt::handleRequest(kernel::ipc::Message& message)
{
    if(message.type == sys::dev::msg::Type::TRANSCIEVER)
    {
        auto& request = static_cast<sys::dev::msg::Transciever&>(message);

        if(owner == kernel::ipc::NULL_OID)
            return getApi().respond(request.setStatus(sys::dev::msg::Transciever::Status::NOT_INITIALIZED));

        if(request.getOperation() == sys::dev::msg::Transciever::Operation::READ)
        {
            if(owner != request.sender)
                return getApi().respond(request.setStatus(sys::dev::msg::Transciever::Status::LOCKED));

            if(readRequest.hasValue())
                return getApi().respond(request.setStatus(sys::dev::msg::Transciever::Status::BUSY).setOutputLength(0));

            readRequest.store(request);

            auto buffer = request.getOutputBuffer();
            auto result = uart.receiveIt(buffer.data(), request.getInputLength());

            if(not result)
            {
                readRequest.release();
                return getApi().respond(request.setStatus(sys::dev::msg::Transciever::Status::DEVICE_ERROR).setOutputLength(0));
            }
        }
        else if(request.getOperation() == sys::dev::msg::Transciever::Operation::WRITE)
        {
            if(owner != request.sender)
                return getApi().respond(request.setStatus(sys::dev::msg::Transciever::Status::LOCKED));

            if(writeRequest.hasValue())
                return getApi().respond(request.setStatus(sys::dev::msg::Transciever::Status::BUSY).setOutputLength(0));

            writeRequest.store(request);
            
            auto buffer = request.getInputBuffer();
            auto result = uart.transmitIt(buffer.data(), buffer.size());

            if(not result)
            {
                writeRequest.release();
                return getApi().respond(request.setStatus(sys::dev::msg::Transciever::Status::DEVICE_ERROR).setOutputLength(0));
            }
        }
        else
            return handleUnknownRequest(message);

    }
    else if (message.type == sys::dev::msg::Type::OPEN)
        open(message);
    else if (message.type == sys::dev::msg::Type::CLOSE)
        close(message);
}

void UartInterrupt::handleResponse(kernel::ipc::Message& message)
{
}

bool UartInterrupt::acceptsRequest(kernel::ipc::Message::Type type) const
{
    return (type == sys::dev::msg::Type::TRANSCIEVER or 
            type == sys::dev::msg::Type::OPEN or
            type == sys::dev::msg::Type::CLOSE);
}

void UartInterrupt::onInterrupt(const hal::Interrupt& interrupt)
{
    if(interrupt.type != hal::Interrupt::Type::UART)
        return;

    switch (interrupt.code)
    {
    case hal::UartInterrupt::Event::TRANSMIT_COMPLETE:
    {
        if(not writeRequest.hasValue())
            return;

        auto* request = writeRequest.release();
        return getApi().respond(request->setStatus(sys::dev::msg::Transciever::Status::SUCCESS).setOutputLength(request->getInputLength()));
    }

    case hal::UartInterrupt::Event::RECEIVE_COMPLETE:
    {
        if(not readRequest.hasValue())
            return;

        auto* request = readRequest.release();
        return getApi().respond(request->setStatus(sys::dev::msg::Transciever::Status::SUCCESS).setOutputLength(interrupt.value));
    }
    
    case hal::UartInterrupt::Event::ERROR:
    {
        if(readRequest.hasValue())
        {
            auto* request = readRequest.release();
            getApi().respond(request->setStatus(sys::dev::msg::Transciever::Status::DEVICE_ERROR).setOutputLength(0));
        }

        if(writeRequest.hasValue())
        {
            auto* request = writeRequest.release();
            getApi().respond(request->setStatus(sys::dev::msg::Transciever::Status::DEVICE_ERROR).setOutputLength(0));
        }
    }
    default:
        break;
    }
}

void UartInterrupt::open(kernel::ipc::Message& message)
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

void UartInterrupt::close(kernel::ipc::Message& message)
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
