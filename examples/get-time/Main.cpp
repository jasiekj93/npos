/**
 * @file Main.cpp
 * @author Adrian Szczepanski
 * @date 2026-10-13
 */

#include <cassert>

#include <libnpos/kernel/nps/Scheduler.hpp>
#include <libnpos/kernel/ipc/SystemBus.hpp>
#include <libnpos/kernel/ipc/ServiceTask.hpp>
#include <libnpos/driver/service/RtcClock.hpp>

#include <libnpos/driver/emulator/Rtc.hpp>
#include <libnpos/driver/emulator/SystemTick.hpp>
#include "UserApplication.hpp"

int main(int argc, char* argv[])
{
	static constexpr npos::kernel::nps::Task::Priority DEVICE_TASK_PRIORITY = 2;
	static constexpr npos::kernel::nps::Task::Priority USER_TASK_PRIORITY = 1;

	//kernel
	npos::kernel::nps::SchedulerStatic<16> scheduler;
	npos::kernel::ipc::SystemBusStatic<16, 64> systemBus(0);

	//Devices
	npos::kernel::ipc::ServiceTaskStatic<16, 16, 1> deviceTask(DEVICE_TASK_PRIORITY, systemBus);
	assert(scheduler.addTask(deviceTask));
	assert(systemBus.addPort(deviceTask));

	npos::driver::emulator::Rtc rtc;
	npos::driver::service::RtcClock rtcService(deviceTask, rtc, "clock");
	assert(deviceTask.subscribe(rtcService));

	//user app
	npos::kernel::ipc::ServiceTaskStatic<16, 16, 1> userTask(USER_TASK_PRIORITY, systemBus);
	assert(scheduler.addTask(userTask));
	assert(systemBus.addPort(userTask));

	UserApplication userApp(userTask, "clock");
	assert(userTask.subscribe(userApp));

	scheduler.start();
	return 0;
}
