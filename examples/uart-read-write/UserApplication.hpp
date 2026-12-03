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

                std::cout << "Writing Uart" << std::endl;
                npos::sys::dev::api::transcieverWrite(*this, devOid, { input, 1024 });
            }
            else
            {
                std::cout << "Failed to open device" << std::endl;
                //close example
                exit(1);
            }
        }
        else if (message.type == npos::sys::dev::msg::Type::TRANSCIEVER) 
        {
            auto& response = static_cast<npos::sys::dev::msg::Transciever&>(message);

            if(response.getStatus() == npos::sys::dev::msg::Transciever::Status::SUCCESS)
            {
                if(response.getOperation() == npos::sys::dev::msg::Transciever::Operation::WRITE)
                {
                    std::cout << "Uart write completed successfully." << std::endl;
                    std::cout << "Reading from Uart" << std::endl;
                    npos::sys::dev::api::transcieverRead(*this, devOid, 1024, { output, 1024 });
                }
                else if(response.getOperation() == npos::sys::dev::msg::Transciever::Operation::READ)
                {
                    std::cout << "Uart read completed successfully." << std::endl;
                    //close example
                    exit(0);
                }
            }
            else
            {
                std::cout << "Uart operation failed." << std::endl;
                //close example
                exit(1);
            }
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
    uint8_t output[1024];
};