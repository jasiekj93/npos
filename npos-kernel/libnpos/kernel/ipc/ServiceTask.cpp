/**
 * @file ServiceTask.cpp
 * @author Adrian Szczepanski
 * @date 29-09-2026
 */

#include "ServiceTask.hpp"

using namespace npos::kernel::ipc;

ServiceTask::ServiceTask(Priority priority, ServiceListInt& services, RequestQueueInt& requestQueue,
    ResponseQueueInt& responseQueue, Bus& bus)
    : nps::Task(priority)
    , services(services)
    , requestQueue(requestQueue)
    , responseQueue(responseQueue)
    , bus(bus)
{
}

bool ServiceTask::subscribe(Service& service)
{
    if(services.full() or services.size() >= MAX_SERVICES)
        return false;

    auto id = services.size();
    services.push_back(&service);
    service.setId(id);
    return true;
}

bool ServiceTask::accepts(Message::Type type) const
{
    for(auto& service : services)
    {
        if(service->acceptsRequest(type))
            return true;
    }

    return false;
}

void ServiceTask::receiveRequest(const Message& message)
{
    enqueue(requestQueue, message);
}

void ServiceTask::receiveResponse(const Message& message)
{
    enqueue(responseQueue, message);
}

void ServiceTask::handleUnknownRequest(Message& message)
{
    if(message.recipient.serviceId < services.size())
        services[message.recipient.serviceId]->handleUnknownRequest(message);
    else
    {
        message.output.status = Message::STATUS_SERVICE_NOT_FOUND;
        bus.respond(message);
    }
}

void ServiceTask::initialize()
{
    for(auto& service : services)
        service->initialize();
}

bool ServiceTask::isReady() const
{
    return not requestQueue.empty() or not responseQueue.empty();
}

void ServiceTask::process()
{
    if(not responseQueue.empty())
    {
        auto message = responseQueue.front();
        dispatchResponse(*message);
        responseQueue.pop();
        bus.release(message);
    }
    else if(not requestQueue.empty())
    {
        auto message = requestQueue.front();
        dispatchRequest(*message);
        requestQueue.pop();
        bus.release(message);
    }
}

void ServiceTask::send(Service& sender, Message& message)
{
    message.sender = sender.getOid();

    if(message.recipient.portId == getId())
        dispatchRequest(message);
    else
    {
        if(message.recipient == NULL_OID)
            dispatchRequest(message);

        bus.send(message);
    }
}

void ServiceTask::respond(Message& message)
{
    if(message.sender.portId == getId())
        dispatchResponse(message);
    else
        bus.respond(message);
}

void ServiceTask::dispatchRequest(Message& message)
{
    auto recipientId = message.recipient.serviceId;

    if(recipientId == NULL_SERVICE)
    {
        bool handled = false;

        for(auto& service : services)
        {
            // Skip the service that sent the message to avoid handling its own request.
            if(service->getOid() == message.sender)
                continue;

            if(service->acceptsRequest(message.type))
            {
                service->handleRequest(message);
                handled = true;
            }
        }

        // Without a port in the recipient this is a broadcast, nobody has to answer it.
        if(not handled and message.recipient.portId != NULL_PORT)
            rejectRequest(message);
    }
    else if(recipientId >= services.size())
        rejectRequest(message);
    else if(services[recipientId]->acceptsRequest(message.type))
        services[recipientId]->handleRequest(message);
    else
        rejectRequest(message, services[recipientId]);
}

void ServiceTask::dispatchResponse(Message& message)
{
    if(message.sender.serviceId < services.size())
        services[message.sender.serviceId]->handleResponse(message);
}

void ServiceTask::rejectRequest(Message& message, Service* service)
{
    if(service)
        service->handleUnknownRequest(message);
    else
    {
        message.output.status = Message::STATUS_SERVICE_NOT_FOUND;
        respond(message);
    }
}

void ServiceTask::enqueue(etl::iqueue<Message*>& queue, const Message& message)
{
    auto& pending = const_cast<Message&>(message);

    if(queue.full())
        return bus.release(&pending);

    queue.push(&pending);
}
