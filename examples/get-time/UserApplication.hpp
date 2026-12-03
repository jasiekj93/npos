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

                std::cout << "Getting time from device." << std::endl;
                npos::sys::dev::api::getTime(*this, devOid);
            }
            else
            {
                std::cout << "Failed to open device" << std::endl;
                //close example
                exit(1);
            }
        }
        else if (message.type == npos::sys::dev::msg::Type::CLOCK) 
        {
            auto& response = static_cast<npos::sys::dev::msg::Clock&>(message);

            if(response.getStatus() == npos::sys::dev::msg::Clock::Status::SUCCESS)
            {
                auto timestamp = response.getOutputTimestamp();
                std::cout << "Current time: " << timestamp << std::endl;
            }
            else
            {
                std::cout << "Failed to get time from device" << std::endl;
            }

            //close example
            exit(static_cast<int>(response.getStatus()));
        }
    }

    bool acceptsRequest(npos::kernel::ipc::Message::Type type) const override
    {
        return false;
    }

private:
    etl::string_view devName;
    npos::kernel::ipc::Oid devOid;
};