#pragma once

/**
 * @file ServiceTask.hpp
 * @author Adrian Szczepanski
 * @date 29-09-2026
 */

#include <etl/queue.h>
#include <etl/vector.h>

#include <libnpos/kernel/nps/Task.hpp>
#include <libnpos/kernel/ipc/Service.hpp>
#include <libnpos/kernel/ipc/Port.hpp>
#include <libnpos/kernel/ipc/Bus.hpp>

namespace npos::kernel::ipc
{
    class ServiceTask : public nps::Task, public Port, public Service::Api
    {
    public:
        static constexpr size_t MAX_SERVICES = NULL_SERVICE;

        using ServiceListInt = etl::ivector<Service*>;
        using RequestQueueInt = etl::iqueue<Message*>;
        using ResponseQueueInt = etl::iqueue<Message*>;

        template<size_t N>
        using RequestQueue = etl::queue<Message*, N>;

        template<size_t N>
        using ResponseQueue = etl::queue<Message*, N>;

        template<size_t N>
        using ServiceList = etl::vector<Service*, N>;

        ServiceTask(Priority priority, ServiceListInt& services, RequestQueueInt& requestQueue,
            ResponseQueueInt& responseQueue, Bus& bus);

        bool subscribe(Service& service);

        //Port
        bool accepts(Message::Type type) const override;
        void receiveRequest(const Message& message) override;
        void receiveResponse(const Message& message) override;
        // No service accepts the type, so the addressed one (if any) can only get the unknown request.
        void handleUnknownRequest(Message& message) override;

        //nps::Task
        void initialize() override;
        bool isReady() const override;
        // Responses go first, they finish operations that already run.
        void process() override;

        //Service::Api
        void send(Service& sender, Message& message) override;
        void respond(Message& message) override;

        PortId getPortId() const override
        {
            return getId();
        }

    protected:
        void dispatchRequest(Message& message);
        void dispatchResponse(Message& message);
        // The service may change the status in its handler, otherwise the sender gets STATUS_MESSAGE_NOT_SUPPORTED.
        void rejectRequest(Message& message, Service* service = nullptr);

        inline auto& getServices() { return services; }
        inline const auto& getServices() const { return services; }

    private:
        // A message that does not fit is given back to the bus, otherwise its pool slot would leak.
        void enqueue(etl::iqueue<Message*>& queue, const Message& message);

        ServiceListInt& services;
        RequestQueueInt& requestQueue;
        ResponseQueueInt& responseQueue;
        Bus& bus;
    };


    template <size_t REQUEST_SIZE, size_t RESPONSE_SIZE, size_t SERVICES>
    class ServiceTaskStatic : public ServiceTask
    {
    public:
        ServiceTaskStatic(Priority priority, Bus& bus)
            : ServiceTask(priority, servicesStatic, requestQueueStatic, responseQueueStatic, bus)
        {
        }

    private:
        ServiceList<SERVICES> servicesStatic;
        RequestQueue<REQUEST_SIZE> requestQueueStatic;
        ResponseQueue<RESPONSE_SIZE> responseQueueStatic;
    };
}