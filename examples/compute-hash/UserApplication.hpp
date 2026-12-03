#pragma once

/**
 * @file UserApplication.hpp
 * @author Adrian Szczepanski
 * @date 29-09-2026
 */

#include <iostream>

#include <libnpos/kernel/ipc/Service.hpp>
#include <libnpos/sys/dev/Api.hpp>

class UserApplication : public npos::kernel::ipc::Service
{
public:
	UserApplication(Api& api, etl::string_view devName) 
        : npos::kernel::ipc::Service(api) 
        , devName(devName)
        {}

    void initialize() override
    {
        npos::sys::dev::api::open(*this, devName);
        std::cout << "UserApplication initialized." << std::endl;
    }

    void handleRequest(npos::kernel::ipc::Message& message) override {}

    void handleResponse(npos::kernel::ipc::Message& message) override
    {
        if (message.type == npos::sys::dev::msg::Type::OPEN) 
        {
            auto& response = static_cast<npos::sys::dev::msg::Open&>(message);

            if(response.getStatus() == npos::sys::dev::msg::Open::Status::SUCCESS)
            {
                std::cout << "Device opened." << std::endl;
                devOid = response.getOpened();

                std::cout << "Computing hash" << std::endl;
                npos::sys::dev::api::hashAccumulateEnd(*this, devOid, input, output);
            }
        }
        else if (message.type == npos::sys::dev::msg::Type::HASH) 
        {
            auto& response = static_cast<npos::sys::dev::msg::Hash&>(message);

            if(response.getStatus() == npos::sys::dev::msg::Hash::Status::SUCCESS)
            {
                std::cout << "Hash computed successfully." << std::endl;
            }
            else
            {
                std::cout << "Hash computation failed." << std::endl;
            }

            //close example
            exit(0);
        }
    }

    bool acceptsRequest(npos::kernel::ipc::Message::Type type) const override
    {
        return false;
    }

private:
    etl::string_view devName;
    npos::kernel::ipc::Oid devOid;
    uint8_t input[1024];
    uint8_t output[32];
};
