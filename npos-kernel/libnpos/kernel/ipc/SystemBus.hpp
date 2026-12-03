#pragma once

/**
 * @file SystemBus.hpp
 * @author Adrian Szczepanski
 * @date 29-09-2026
 */

#include <etl/vector.h>
#include <etl/pool.h>

#include <libnpos/kernel/ipc/Port.hpp>
#include <libnpos/kernel/ipc/Bus.hpp>

namespace npos::kernel::ipc
{
    class SystemBus : public Bus
    {
    public:
        static constexpr size_t MAX_PORTS = NULL_PORT;

        using PortListInt = etl::ivector<Port*>;
        using PoolInt = etl::ipool;
        
        template <size_t N>
        using Pool = etl::pool<Message, N>;

        template <size_t N>
        using PortList = etl::vector<Port*, N>;

        SystemBus(PortListInt& ports, PoolInt& pool, PortId initialPort);

        bool addPort(Port& port);

        inline void setSuccesor(SystemBus& succ)
        {
            succesor = &succ;
        }

        void send(Message& message) override;
        void respond(Message& message) override;
        void release(Message* messagePtr) override;

    protected:
        // Messages already in the pool are used as they are; others are copied once. Null when the pool is exhausted.
        Message* allocate(const Message& message);
        void broadcast(Message& message);
        void broadcastToPorts(Message& message);
        bool respondToPort(Message& message);
        void sendTo(PortId portId, Message& message);
        bool sendToPort(PortId portId, Message& message);
        // The port is null when there is no port with the requested id.
        void reject(Message& message, Port* port = nullptr);
        size_t getIndex(PortId id) const;

    private:
        PortListInt& ports;
        PoolInt& pool;
        PortId initialPort;
        SystemBus* succesor;
    };

    template<size_t PORTS, size_t POOL_SIZE>
    class SystemBusStatic : public SystemBus
    {
    public:
        SystemBusStatic(PortId initialPort)
            : SystemBus(portsStatic, poolStatic, initialPort)
        {
        }

    private:
        PortList<PORTS> portsStatic;
        Pool<POOL_SIZE> poolStatic;
    };
}