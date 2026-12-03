/**
 * @file FsmService.cpp
 * @author Adrian Szczepanski
 * @date 29-09-2026
 */

#include "FsmService.hpp"

using namespace npos::kernel::ipc;

FsmService::State::ID FsmService::State::handleUnknownRequest(Message& message)
{
    fsm.Service::handleUnknownRequest(message);
    return id;
}

FsmService::FsmService(Api& api, State* states[])
    : Service(api)
    , states(states)
{
}

bool FsmService::acceptsRequest(Message::Type type) const
{
    if(not isRunning)
        return false;

    if(currentState == nullptr)
        return false;

    return currentState->acceptsRequest(type);
}

void FsmService::handleRequest(Message& message)
{
    if(acceptsRequest(message.type))
        setState(currentState->handleRequest(message));
    else
        handleUnknownRequest(message);
}

void FsmService::handleResponse(Message& message)
{
    if(not isRunning)
        return;

    if(currentState != nullptr)
        setState(currentState->handleResponse(message));
}

void FsmService::handleUnknownRequest(Message& message)
{
    if(not isRunning or currentState == nullptr)
        return Service::handleUnknownRequest(message);

    setState(currentState->handleUnknownRequest(message));
}

void FsmService::start()
{
    if(states == nullptr or states[0] == nullptr)
        return;

    isRunning = true;
    currentState = states[0];
    currentState->onEnter();
}

void FsmService::setState(State::ID id)
{
    if(not isRunning)
        return;

    if(currentState->getId() == id or
        id == State::NO_STATE_CHANGE)
        return;

    currentState->onExit();
    currentState = states[id];
    currentState->onEnter();
}
