#pragma once

/**
 * @file Count.hpp
 * @author Adrian Szczepanski
 * @date 24-11-2026
 */

#include <libnpos/kernel/ipc/Service.hpp>
#include <libnpos/kernel/ipc/MessageStore.hpp>
#include <libnpos/sys/fs/Api.hpp>
#include <libnpos/mdlwr/fs/msg/dir/Count.hpp>

namespace npos::mdlwr::fs::service::dir
{
    class Count : public kernel::ipc::Service
    {
    public:
        Count(Api& api) 
            : kernel::ipc::Service(api)
            , currentRequest(*this)
        {

        }

        void handleRequest(kernel::ipc::Message& message) override
        {
            auto& request = static_cast<msg::dir::Count&>(message);

            if(currentRequest.hasValue())
                return api.respond(request.setStatus(msg::Status::BUSY));

            currentRequest.store(request);
            count = 0;
            operationError = false;
            npos::sys::fs::api::dir::open(*this, request.getPath());
        }

        void handleResponse(kernel::ipc::Message& message) override
        {
            if(not currentRequest.hasValue()) 
                return;

            switch(message.type)
            {
                case npos::sys::fs::msg::Type::DIR_OPEN:
                    onDirOpen(static_cast<npos::sys::fs::msg::dir::Open&>(message));
                    break;
                case npos::sys::fs::msg::Type::DIR_READ:
                    onDirRead(static_cast<npos::sys::fs::msg::dir::Read&>(message));
                    break;
                case npos::sys::fs::msg::Type::DIR_CLOSE:
                    onDirClose(static_cast<npos::sys::fs::msg::dir::Close&>(message));
                    break;
                default:
                    break;
            }
        }

        bool acceptsRequest(kernel::ipc::Message::Type type) const override
        {
            return type == msg::Type::DIR_COUNT;
        }

    protected:
        void onDirOpen(npos::sys::fs::msg::dir::Open& response)
        {
            if(response.getStatus() == npos::sys::fs::msg::Status::LOCKED)
                return api.respond(currentRequest.release()->setStatus(msg::Status::BUSY));
            else if(response.getStatus() == npos::sys::fs::msg::Status::NOT_A_DIRECTORY)
                return api.respond(currentRequest.release()->setStatus(msg::Status::NOT_A_DIRECTORY));
            else if(response.getStatus() == npos::sys::fs::msg::Status::NO_DIR_ENTRY)
                return api.respond(currentRequest.release()->setStatus(msg::Status::DIR_NOT_FOUND));
            else if(response.getStatus() == npos::sys::fs::msg::Status::SUCCESS)
            {
                directory = response.getOpened();
                npos::sys::fs::api::dir::read(*this, directory, info);
            }
            else
                api.respond(currentRequest.release()->setStatus(msg::Status::DEVICE_ERROR));
        }

        void onDirRead(npos::sys::fs::msg::dir::Read& response)
        {
            if(response.getStatus() == npos::sys::fs::msg::Status::SUCCESS)
            {
                ++count;
                npos::sys::fs::api::dir::read(*this, directory, info);
            }
            else if(response.getStatus() == npos::sys::fs::msg::Status::END_OF_DIRECTORY)
                npos::sys::fs::api::dir::close(*this, directory);
            else
            {
                operationError = true;
                npos::sys::fs::api::dir::close(*this, directory);
            }

        }

        void onDirClose(npos::sys::fs::msg::dir::Close& response)
        {
            auto* request = currentRequest.release();

            if(response.getStatus() != npos::sys::fs::msg::Status::SUCCESS)
                operationError = true;

            if(operationError)
            {
                request->setStatus(msg::Status::DEVICE_ERROR);
                request->setCount(0);
            }
            else
            {
                request->setStatus(msg::Status::SUCCESS);
                request->setCount(count);
            }

            api.respond(*request);
        }

    private:
        kernel::ipc::MessageStore<msg::dir::Count> currentRequest;
        kernel::ipc::Oid directory;
        npos::sys::fs::Info info;
        unsigned count;
        bool operationError;
    };
}