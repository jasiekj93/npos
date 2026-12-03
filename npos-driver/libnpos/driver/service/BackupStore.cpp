/**
 * @file BackupStore.cpp
 * @author Adrian Szczepanski
 * @date 02-10-2026
 */

#include "BackupStore.hpp"

using namespace npos;
using namespace npos::driver::service;

BackupStore::BackupStore(Api& api, hal::BackupRegisters& backupRegisters, etl::string_view name)
    : kernel::ipc::Service(api)
    , backupRegisters(backupRegisters)
    , name(name)
    , owner(kernel::ipc::NULL_OID)
{
}

void BackupStore::handleRequest(kernel::ipc::Message& message)
{
    if(message.type == sys::dev::msg::Type::BACKUP_REGISTERS)
    {
        auto& request = static_cast<sys::dev::msg::BackupRegisters&>(message);

        if(owner == kernel::ipc::NULL_OID)
            return getApi().respond(request.setStatus(sys::dev::msg::BackupRegisters::Status::NOT_INITIALIZED));

        if(message.sender != owner)
            return getApi().respond(request.setStatus(sys::dev::msg::BackupRegisters::Status::LOCKED));

        if(request.getValue() == nullptr)
            return getApi().respond(request.setStatus(sys::dev::msg::BackupRegisters::Status::INVALID_VALUE_PTR));

        if(request.getRegister() >= hal::BackupRegisters::COUNT)
            return getApi().respond(request.setStatus(sys::dev::msg::BackupRegisters::Status::INVALID_REGISTER));

        if(request.getOperation() == sys::dev::msg::BackupRegisters::Operation::READ)
            backupRead(request);
        else if(request.getOperation() == sys::dev::msg::BackupRegisters::Operation::WRITE)
            backupWrite(request);
        else
            handleUnknownRequest(message);
    }
    else if (message.type == sys::dev::msg::Type::OPEN)
        open(message);
    else if (message.type == sys::dev::msg::Type::CLOSE)
        close(message);
}

void BackupStore::handleResponse(kernel::ipc::Message&)
{
}

bool BackupStore::acceptsRequest(kernel::ipc::Message::Type type) const
{
    return (type == sys::dev::msg::Type::BACKUP_REGISTERS) or
            (type == sys::dev::msg::Type::OPEN) or
            (type == sys::dev::msg::Type::CLOSE);
}

void BackupStore::backupRead(sys::dev::msg::BackupRegisters& request)
{
    request.setValue(backupRegisters.read(request.getRegister()));
    getApi().respond(request.setStatus(sys::dev::msg::BackupRegisters::Status::SUCCESS));
}

void BackupStore::backupWrite(sys::dev::msg::BackupRegisters& request)
{
    backupRegisters.write(request.getRegister(), *request.getValue());
    getApi().respond(request.setStatus(sys::dev::msg::BackupRegisters::Status::SUCCESS));
}

void BackupStore::open(kernel::ipc::Message& message)
{
    auto& request = static_cast<sys::dev::msg::Open&>(message);

    if(request.getName() != name)
        return;

    if(owner == request.sender)
        return api.respond(request.setStatus(sys::dev::msg::Open::Status::ALREADY_OPENED));

    if(owner != kernel::ipc::NULL_OID)
        return api.respond(request.setStatus(sys::dev::msg::Open::Status::LOCKED));

    backupRegisters.enableAccess();
    owner = message.sender;

    auto status = sys::dev::msg::Open::Status::SUCCESS;
    api.respond(request.setStatus(status).setOpened(getOid()));
}

void BackupStore::close(kernel::ipc::Message& message)
{
    auto& request = static_cast<sys::dev::msg::Close&>(message);

    if(owner == kernel::ipc::NULL_OID)
        return api.respond(request.setStatus(sys::dev::msg::Close::Status::NOT_INITIALIZED));

    if(owner != message.sender)
        return api.respond(request.setStatus(sys::dev::msg::Close::Status::LOCKED));

    owner = kernel::ipc::NULL_OID;
    backupRegisters.disableAccess();
    api.respond(request.setStatus(sys::dev::msg::Close::Status::SUCCESS));
}
