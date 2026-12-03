/**
 * @file Main.cpp
 * @author Adrian Szczepanski
 * @date 2026-10-13
 */

#include <cassert>

#include <libnpos/kernel/nps/Scheduler.hpp>
#include <libnpos/kernel/ipc/SystemBus.hpp>
#include <libnpos/kernel/ipc/ServiceTask.hpp>
#include <libnpos/littlefs/task/Littlefs.hpp>

#include <libnpos/driver/emulator/Flash.hpp>
#include <libnpos/driver/emulator/ICache.hpp>
#include <libnpos/driver/emulator/SystemTick.hpp>
#include "UserApplication.hpp"

int main(int argc, char* argv[])
{
	static constexpr npos::kernel::nps::Task::Priority USER_TASK_PRIORITY = 1;
	static constexpr npos::kernel::nps::Task::Priority FILESYSTEM_TASK_PRIORITY = 2;

	//kernel
	npos::kernel::nps::SchedulerStatic<16> scheduler;
	npos::kernel::ipc::SystemBusStatic<16, 64> systemBus(0);

	//Filesystem
	npos::driver::emulator::Flash flash(true);
	npos::driver::emulator::ICache icache(true);
	npos::littlefs::task::LittlefsStatic<32, 8> filesystemTask(FILESYSTEM_TASK_PRIORITY, systemBus, flash, &icache);
	assert(scheduler.addTask(filesystemTask));
	assert(systemBus.addPort(filesystemTask));

	//user app
	npos::kernel::ipc::ServiceTaskStatic<16, 16, 1> userTask(USER_TASK_PRIORITY, systemBus);
	assert(scheduler.addTask(userTask));
	assert(systemBus.addPort(userTask));

	UserApplication userApp(userTask);
	assert(userTask.subscribe(userApp));

	scheduler.start();
	return 0;
}
