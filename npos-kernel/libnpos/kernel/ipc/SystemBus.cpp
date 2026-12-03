/**
 * @file SystemBus.cpp
 * @author Adrian Szczepanski
 * @date 29-09-2026
 */

#include "SystemBus.hpp"

using namespace npos::kernel::ipc;

SystemBus::SystemBus(PortListInt& ports, PoolInt& pool, PortId initialPort)
    : ports(ports)
    , pool(pool)
    , initialPort(initialPort)
    , succesor(nullptr)
{
}

bool SystemBus::addPort(Port& port)
{
    if(ports.full() or ports.size() >= MAX_PORTS)
        return false;

    auto portId = ports.size() + initialPort;
    port.setId(portId);
    ports.push_back(&port);
    return true;
}

void SystemBus::send(Message& message)
{
    if(message.recipient.portId != NULL_PORT)
        sendTo(message.recipient.portId, message);
    else
        broadcast(message);
}

void SystemBus::respond(Message& message)
{
    if(respondToPort(message))
        return;

    // One hop only, successors point at each other.
    if(succesor)
        succesor->respondToPort(message);
}

void SystemBus::release(Message* messagePtr)
{
    if(not messagePtr or not pool.is_in_pool(messagePtr))
        return;

    if(messagePtr->referenceCount > 0)
        messagePtr->referenceCount--;

    if(messagePtr->referenceCount == 0)
        pool.release(messagePtr);
}

Message* SystemBus::allocate(const Message& message)
{
    if(pool.is_in_pool(&message))
        return const_cast<Message*>(&message);

    if(pool.full())
        return nullptr;

    auto copy = new (pool.allocate<Message>()) Message(message);
    copy->referenceCount = 0;
    return copy;
}

void SystemBus::broadcast(Message& message)
{
    broadcastToPorts(message);

    if(succesor)
        succesor->broadcastToPorts(message);
}

void SystemBus::broadcastToPorts(Message& message)
{
    auto messagePtr = allocate(message);

    if(not messagePtr)
        return;

    // The bus keeps its own reference, a port may release the message from within receiveRequest.
    messagePtr->referenceCount++;

    for(auto& port : ports)
    {
        if(port->getId() != message.sender.portId and
            port->accepts(message.type))
        {
            messagePtr->referenceCount++;
            port->receiveRequest(*messagePtr);
        }
    }

    release(messagePtr);
}

bool SystemBus::respondToPort(Message& message)
{
    auto index = getIndex(message.sender.portId);

    if(index >= ports.size())
        return false;

    if(auto messagePtr = allocate(message))
    {
        messagePtr->referenceCount++;
        ports[index]->receiveResponse(*messagePtr);
    }

    return true;
}

void SystemBus::sendTo(PortId portId, Message& message)
{
    if(sendToPort(portId, message))
        return;

    // One hop only, successors point at each other.
    if(succesor and succesor->sendToPort(portId, message))
        return;
    else
        reject(message);
}

bool SystemBus::sendToPort(PortId portId, Message& message)
{
    auto index = getIndex(portId);

    if(index >= ports.size())
        return false;

    auto& port = *ports[index];

    if(not port.accepts(message.type))
    {
        reject(message, &port);
        return true;
    }

    if(auto messagePtr = allocate(message))
    {
        messagePtr->referenceCount++;
        port.receiveRequest(*messagePtr);
    }

    return true;
}

void SystemBus::reject(Message& message, Port* port)
{
    if(port)
        port->handleUnknownRequest(message);
    else
    {
        message.output.status = Message::STATUS_PORT_NOT_FOUND;
        respond(message);
    }
}

size_t SystemBus::getIndex(PortId id) const
{
    return static_cast<size_t>(id) - static_cast<size_t>(initialPort);
}
