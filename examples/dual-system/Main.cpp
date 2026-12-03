/**
 * @file Main.cpp
 * @author Adrian Szczepanski
 * @date 2026-09-15
 */

#include <cassert>

#include <libnpos/kernel/ipc/ServiceTask.hpp>
#include <libnpos/kernel/ipc/SystemBus.hpp>
#include <libnpos/driver/service/RtcClock.hpp>
#include <libnpos/kernel/nps/Scheduler.hpp>

#include <libnpos/driver/emulator/Rtc.hpp>
#include "UserApplication.hpp"

int main(int argc, char* argv[])
{
	static constexpr npos::kernel::nps::Task::Priority DEVICE_TASK_PRIORITY = 2;
	static constexpr npos::kernel::nps::Task::Priority USER_TASK_PRIORITY = 1;

	static constexpr npos::kernel::ipc::PortId PRIMARY_BUS_START_ID = 0;
	static constexpr npos::kernel::ipc::PortId SECONDARY_BUS_START_ID = 128;

	//kernel primary
	npos::kernel::nps::SchedulerStatic<32> primaryScheduler;
	npos::kernel::ipc::SystemBusStatic<32, 64> primarySystemBus(PRIMARY_BUS_START_ID);

	//kernel secondary
	npos::kernel::nps::SchedulerStatic<32> secondaryScheduler;
	npos::kernel::ipc::SystemBusStatic<32, 64> secondarySystemBus(SECONDARY_BUS_START_ID);

	//connect kernels
	primaryScheduler.setSuccesor(secondaryScheduler);
	primarySystemBus.setSuccesor(secondarySystemBus);
	secondarySystemBus.setSuccesor(primarySystemBus);
	
	//Devices
	npos::kernel::ipc::ServiceTaskStatic<32, 32, 1> deviceTask(DEVICE_TASK_PRIORITY, primarySystemBus);
	assert(primarySystemBus.addPort(deviceTask));
	assert(primaryScheduler.addTask(deviceTask));

	npos::driver::emulator::Rtc rtc;
	npos::driver::service::RtcClock rtcClock(deviceTask, rtc, "clock");
	assert(deviceTask.subscribe(rtcClock));

	//user app
	npos::kernel::ipc::ServiceTaskStatic<16, 16, 1> userTask(USER_TASK_PRIORITY, secondarySystemBus);
	assert(secondaryScheduler.addTask(userTask));
	assert(secondarySystemBus.addPort(userTask));

	UserApplication userApp(userTask, "clock");
	assert(userTask.subscribe(userApp));

	primaryScheduler.start();

	return 0;
}
