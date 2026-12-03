/**
 * @file Api.cpp
 * @author Adrian Szczepanski
 * @date 29-09-2026
 */

#include "Api.hpp"

namespace npos::sys::dev::api
{
    using namespace kernel;

    void open(ipc::Service& sender, etl::string_view name)
    {
        msg::Open request(name);
        sender.getApi().send(sender, request);
    }

    void close(ipc::Service& sender, ipc::Oid oid)
    {
        msg::Close request(oid);
        sender.getApi().send(sender, request);
    }

    void getTime(ipc::Service& sender, ipc::Oid oid)
    {
        msg::Clock request(oid, msg::Clock::GET_TIME);
        sender.getApi().send(sender, request);
    }

    void setTime(ipc::Service& sender, ipc::Oid oid, Timestamp timestamp)
    {
        msg::Clock request(oid, msg::Clock::SET_TIME, timestamp);
        sender.getApi().send(sender, request);
    }

    void ledOn(ipc::Service& sender, ipc::Oid oid, msg::Led::Id ledId)
    {
        msg::Led request(oid, ledId, msg::Led::ON);
        sender.getApi().send(sender, request);
    }

    void ledOff(ipc::Service& sender, ipc::Oid oid, msg::Led::Id ledId)
    {
        msg::Led request(oid, ledId, msg::Led::OFF);
        sender.getApi().send(sender, request);
    }

    void ledToggle(ipc::Service& sender, ipc::Oid oid, msg::Led::Id ledId)
    {
        msg::Led request(oid, ledId, msg::Led::TOGGLE);
        sender.getApi().send(sender, request);
    }

    void hashCompute(ipc::Service& sender, ipc::Oid oid, etl::span<const uint8_t> input, etl::span<uint8_t> output)
    {
        msg::Hash request(oid, msg::Hash::COMPUTE, input, output);
        sender.getApi().send(sender, request);
    }

    void hashAccumulate(ipc::Service& sender, ipc::Oid oid, etl::span<const uint8_t> input)
    {
        msg::Hash request(oid, msg::Hash::ACCUMULATE, input);
        sender.getApi().send(sender, request);
    }

    void hashAccumulateEnd(ipc::Service& sender, ipc::Oid oid, etl::span<const uint8_t> input, etl::span<uint8_t> output)
    {
        msg::Hash request(oid, msg::Hash::ACCUMULATE_END, input, output);
        sender.getApi().send(sender, request);
    }

    void backupRead(ipc::Service& sender, ipc::Oid oid, msg::BackupRegisters::Register reg, msg::BackupRegisters::Value& output)
    {
        msg::BackupRegisters request(oid, msg::BackupRegisters::READ, reg, &output);
        sender.getApi().send(sender, request);
    }

    void backupWrite(ipc::Service& sender, ipc::Oid oid, msg::BackupRegisters::Register reg, msg::BackupRegisters::Value& input)
    {
        msg::BackupRegisters request(oid, msg::BackupRegisters::WRITE, reg, &input);
        sender.getApi().send(sender, request);
    }

    void transcieverRead(ipc::Service& sender, ipc::Oid oid, msg::Transciever::Length maxLength, etl::span<uint8_t> output)
    {
        msg::Transciever request(oid, msg::Transciever::READ, maxLength, output);
        sender.getApi().send(sender, request);
    }

    void transcieverWrite(ipc::Service& sender, ipc::Oid oid, etl::span<const uint8_t> input)
    {
        msg::Transciever request(oid, msg::Transciever::WRITE, input.size(), reinterpret_cast<etl::span<uint8_t>&>(input));
        sender.getApi().send(sender, request);
    }

    void timerRegister(ipc::Service& sender, msg::Timer::Mode mode, Tick interval)
    {
        msg::Timer request(sender.getOid(), mode, interval);
        sender.getApi().send(sender, request);
    }
}
