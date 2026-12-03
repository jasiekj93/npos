/**
 * @file HashProcessor.cpp
 * @author Adrian Szczepanski
 * @date 01-10-2026
 */

#include "HashProcessor.hpp"

using namespace npos;
using namespace npos::driver::service;

HashProcessor::HashProcessor(Api& api, InterruptQueueInt& interruptQueue, hal::Hash& hash, etl::string_view name)
    : InterruptService(api, interruptQueue, hash)
    , hash(hash)
    , name(name)
    , currentRequest(*this)
    , owner(kernel::ipc::NULL_OID)
{
}

void HashProcessor::handleRequest(kernel::ipc::Message& message)
{
    if(message.type == sys::dev::msg::Type::HASH)
    {
        auto& request = static_cast<sys::dev::msg::Hash&>(message);

        if(owner == kernel::ipc::NULL_OID)
            return getApi().respond(request.setStatus(sys::dev::msg::Hash::Status::NOT_INITIALIZED));

        if(owner != message.sender)
            return getApi().respond(request.setStatus(sys::dev::msg::Hash::Status::LOCKED));

        if(currentRequest.hasValue())
            return getApi().respond(request.setStatus(sys::dev::msg::Hash::Status::BUSY));

        if(request.getOperation() == sys::dev::msg::Hash::Operation::ACCUMULATE)
        {
            currentRequest.store(request); 
            bool finished = false;

            if(not hash.accumulateIt(request.getInput(), finished))
            {
                currentRequest.release();
                return getApi().respond(request.setStatus(sys::dev::msg::Hash::Status::DEVICE_FAILURE));
            }
            if(finished)
            {
                currentRequest.release();
                return getApi().respond(request.setStatus(sys::dev::msg::Hash::Status::SUCCESS));
            }
        }
        else if(request.getOperation() == sys::dev::msg::Hash::Operation::ACCUMULATE_END)
        {
            if(request.getOutput().size() != hal::Hash::DIGEST_SIZE)
                return getApi().respond(request.setStatus(sys::dev::msg::Hash::Status::INVALID_OUTPUT_SIZE));

            currentRequest.store(request);

            if(not hash.accumulateEndIt(request.getInput(), request.getOutput()))
            {
                currentRequest.release();
                return getApi().respond(request.setStatus(sys::dev::msg::Hash::Status::DEVICE_FAILURE));
            }
        }
        else if(request.getOperation() == sys::dev::msg::Hash::Operation::COMPUTE)
        {
            if(request.getOutput().size() != hal::Hash::DIGEST_SIZE)
                return getApi().respond(request.setStatus(sys::dev::msg::Hash::Status::INVALID_OUTPUT_SIZE));

            currentRequest.store(request);

            if(not hash.startIt(request.getInput(), request.getOutput()))
            {
                currentRequest.release();
                return getApi().respond(request.setStatus(sys::dev::msg::Hash::Status::DEVICE_FAILURE));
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

void HashProcessor::handleResponse(kernel::ipc::Message& message)
{
}

bool HashProcessor::acceptsRequest(kernel::ipc::Message::Type type) const
{
    return (type == sys::dev::msg::Type::HASH or 
            type == sys::dev::msg::Type::OPEN or
            type == sys::dev::msg::Type::CLOSE);
}

void HashProcessor::onInterrupt(const hal::Interrupt& interrupt)
{
    if(not currentRequest.hasValue())
        return;

    if(interrupt.type != hal::Interrupt::Type::HASH_INT)
        return;

    switch (interrupt.code)
    {
    case hal::Hash::Event::INPUT_COMPLETE:
    {
        auto* constRequest = currentRequest.get();

        if(constRequest->getOperation() != sys::dev::msg::Hash::Operation::ACCUMULATE)
            return;

        auto* request = currentRequest.release();
        return getApi().respond(request->setStatus(sys::dev::msg::Hash::Status::SUCCESS));
    }
    case hal::Hash::Event::DIGEST_COMPLETE:
    {
        auto* constRequest = currentRequest.get();

        if(constRequest->getOperation() == sys::dev::msg::Hash::Operation::ACCUMULATE)
            return;

        auto* request = currentRequest.release();
        return getApi().respond(request->setStatus(sys::dev::msg::Hash::Status::SUCCESS));
    }
    
    case hal::Hash::Event::ERROR:
    {
        auto* request = currentRequest.release();
        return getApi().respond(request->setStatus(sys::dev::msg::Hash::Status::DEVICE_FAILURE));
    }
    default:
        break;
    }
}

void HashProcessor::open(kernel::ipc::Message& message)
{
    auto& request = static_cast<sys::dev::msg::Open&>(message);

    if(request.getName() != name)
        return;

    auto status = sys::dev::msg::Open::Status::SUCCESS;

    if(owner == request.sender)
        return api.respond(request.setStatus(sys::dev::msg::Open::Status::ALREADY_OPENED));

    if(owner != kernel::ipc::NULL_OID)
        return api.respond(request.setStatus(sys::dev::msg::Open::Status::LOCKED));

    if(not hash.init())
        status = sys::dev::msg::Open::Status::INIT_FAILURE;
    else
        owner = request.sender;

    api.respond(request.setStatus(status).setOpened(getOid()));
}

void HashProcessor::close(kernel::ipc::Message& message)
{
    auto& request = static_cast<sys::dev::msg::Close&>(message);

    if(owner == kernel::ipc::NULL_OID)
        return api.respond(request.setStatus(sys::dev::msg::Close::Status::NOT_INITIALIZED));

    if(owner != message.sender)
        return api.respond(request.setStatus(sys::dev::msg::Close::Status::LOCKED));

    owner = kernel::ipc::NULL_OID;
    hash.deinit();
    api.respond(request.setStatus(sys::dev::msg::Close::Status::SUCCESS));
}
