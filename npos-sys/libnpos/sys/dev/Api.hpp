#pragma once

/**
 * @file Api.hpp
 * @author Adrian Szczepanski
 * @date 29-09-2026
 */

#include <etl/span.h>
#include <etl/string_view.h>

#include <libnpos/kernel/ipc/Service.hpp>
#include <libnpos/sys/dev/Tick.hpp>
#include <libnpos/sys/dev/Timestamp.hpp>
#include <libnpos/sys/dev/msg/Clock.hpp>
#include <libnpos/sys/dev/msg/Open.hpp>
#include <libnpos/sys/dev/msg/Close.hpp>
#include <libnpos/sys/dev/msg/Led.hpp>
#include <libnpos/sys/dev/msg/Hash.hpp>
#include <libnpos/sys/dev/msg/BackupRegisters.hpp>
#include <libnpos/sys/dev/msg/Transciever.hpp>
#include <libnpos/sys/dev/msg/Timer.hpp>

namespace npos::sys::dev::api
{
    void open(kernel::ipc::Service& sender, etl::string_view name);
    void close(kernel::ipc::Service& sender, kernel::ipc::Oid oid);

    void getTime(kernel::ipc::Service& sender, kernel::ipc::Oid oid);
    void setTime(kernel::ipc::Service& sender, kernel::ipc::Oid oid, Timestamp timestamp);

    void ledOn(kernel::ipc::Service& sender, kernel::ipc::Oid oid, msg::Led::Id ledId);
    void ledOff(kernel::ipc::Service& sender, kernel::ipc::Oid oid, msg::Led::Id ledId);
    void ledToggle(kernel::ipc::Service& sender, kernel::ipc::Oid oid, msg::Led::Id ledId);

    void hashCompute(kernel::ipc::Service& sender, kernel::ipc::Oid oid, etl::span<const uint8_t> input, etl::span<uint8_t> output);
    void hashAccumulate(kernel::ipc::Service& sender, kernel::ipc::Oid oid, etl::span<const uint8_t> input);
    void hashAccumulateEnd(kernel::ipc::Service& sender, kernel::ipc::Oid oid, etl::span<const uint8_t> input, etl::span<uint8_t> output);

    void backupRead(kernel::ipc::Service& sender, kernel::ipc::Oid oid, msg::BackupRegisters::Register reg, msg::BackupRegisters::Value& output);
    void backupWrite(kernel::ipc::Service& sender, kernel::ipc::Oid oid, msg::BackupRegisters::Register reg, msg::BackupRegisters::Value& input);

    void transcieverRead(kernel::ipc::Service& sender, kernel::ipc::Oid oid, msg::Transciever::Length maxLength, etl::span<uint8_t> output);
    void transcieverWrite(kernel::ipc::Service& sender, kernel::ipc::Oid oid, etl::span<const uint8_t> input);

    void timerRegister(kernel::ipc::Service& sender, msg::Timer::Mode mode, Tick interval);
}
