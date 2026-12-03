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
#include <libnpos/driver/task/Timer.hpp>
#include <libnpos/driver/InterruptServiceTask.hpp>
#include <libnpos/driver/service/UartInterrupt.hpp>
#include <libnpos/driver/service/RtcClock.hpp>
#include <libnpos/driver/service/HashProcessor.hpp>
#include <libnpos/console/task/Terminal.hpp>
#include <libnpos/console/program/Cat.hpp>
#include <libnpos/console/program/Cd.hpp>
#include <libnpos/console/program/Date.hpp>
#include <libnpos/console/program/Echo.hpp>
#include <libnpos/console/program/Hexdump.hpp>
#include <libnpos/console/program/Ls.hpp>
#include <libnpos/console/program/Mkdir.hpp>
#include <libnpos/console/program/Pwd.hpp>
#include <libnpos/console/program/Rmdir.hpp>
#include <libnpos/console/program/Random.hpp>
#include <libnpos/console/program/Touch.hpp>

#include <libnpos/mdlwr/fs/service/file/Read.hpp>
#include <libnpos/mdlwr/fs/service/file/Write.hpp>
#include <libnpos/mdlwr/fs/service/file/Copy.hpp>
#include <libnpos/mdlwr/fs/service/file/Move.hpp>
#include <libnpos/mdlwr/fs/service/dir/Copy.hpp>
#include <libnpos/mdlwr/fs/service/dir/Move.hpp>
#include <libnpos/mdlwr/fs/service/dir/Remove.hpp>
#include <libnpos/mdlwr/dev/service/FileHash.hpp>
#include <libnpos/mdlwr/console/program/Cp.hpp>
#include <libnpos/mdlwr/console/program/Mv.hpp>
#include <libnpos/mdlwr/console/program/Rm.hpp>
#include <libnpos/mdlwr/console/program/Sha256sum.hpp>

#include <libnpos/driver/emulator/Flash.hpp>
#include <libnpos/driver/emulator/ICache.hpp>
#include <libnpos/driver/emulator/ConsoleUart.hpp>
#include <libnpos/driver/emulator/Rtc.hpp>
#include <libnpos/driver/emulator/SystemTick.hpp>
#include <libnpos/driver/emulator/Hash.hpp>

int main(int argc, char* argv[])
{
	static constexpr npos::kernel::nps::Task::Priority CLI_TASK_PRIORITY = 1;
	static constexpr npos::kernel::nps::Task::Priority USER_TASK_PRIORITY = 1;
	static constexpr npos::kernel::nps::Task::Priority DEVICE_TASK_PRIORITY = 2;
	static constexpr npos::kernel::nps::Task::Priority TIMER_TASK_PRIORITY = 3;
	static constexpr npos::kernel::nps::Task::Priority FILESYSTEM_TASK_PRIORITY = 4;
	static constexpr npos::kernel::nps::Task::Priority UART_TASK_PRIORITY = 5;

	//kernel
	npos::kernel::nps::SchedulerStatic<16> scheduler;
	npos::kernel::ipc::SystemBusStatic<16, 64> systemBus(0);

	//Devices
	npos::kernel::ipc::ServiceTaskStatic<16, 16, 1> deviceTask(DEVICE_TASK_PRIORITY, systemBus);
	assert(scheduler.addTask(deviceTask));
	assert(systemBus.addPort(deviceTask));
	
	npos::driver::emulator::Rtc rtc;
	npos::driver::service::RtcClock rtcService(deviceTask, rtc, "rtc");
	assert(deviceTask.subscribe(rtcService));


	npos::driver::InterruptServiceTaskStatic<16, 16, 1> interruptTask(DEVICE_TASK_PRIORITY, systemBus);
	assert(scheduler.addTask(interruptTask));
	assert(systemBus.addPort(interruptTask));

	npos::driver::emulator::Hash hash;
	npos::driver::InterruptService::InterruptQueue<16> hashInterruptQueue;
	npos::driver::service::HashProcessor hashProcessor(interruptTask, hashInterruptQueue, hash, "hash");
	assert(interruptTask.subscribe(hashProcessor));

	//File service task
	npos::kernel::ipc::ServiceTaskStatic<16, 16, 5> fileTask(DEVICE_TASK_PRIORITY, systemBus);
	assert(scheduler.addTask(fileTask));
	assert(systemBus.addPort(fileTask));

	npos::mdlwr::fs::service::file::Read fileRead(fileTask);
	assert(fileTask.subscribe(fileRead));

	npos::mdlwr::fs::service::file::Write fileWrite(fileTask);
	assert(fileTask.subscribe(fileWrite));

	npos::mdlwr::fs::service::file::CopyStatic<256> fileCopy(fileTask);
	assert(fileTask.subscribe(fileCopy));

	npos::mdlwr::fs::service::file::Move fileMove(fileTask);
	assert(fileTask.subscribe(fileMove));

	npos::mdlwr::dev::service::FileHashStatic<256> fileHash(fileTask, "hash");
	assert(fileTask.subscribe(fileHash));

	//Directory service task
	npos::kernel::ipc::ServiceTaskStatic<16, 16, 4> directoryTask(DEVICE_TASK_PRIORITY, systemBus);
	assert(scheduler.addTask(directoryTask));
	assert(systemBus.addPort(directoryTask));

	npos::mdlwr::fs::service::dir::Copy dirCopy(directoryTask);
	assert(directoryTask.subscribe(dirCopy));

	npos::mdlwr::fs::service::dir::Move dirMove(directoryTask);
	assert(directoryTask.subscribe(dirMove));

	npos::mdlwr::fs::service::dir::Remove dirRemove(directoryTask);
	assert(directoryTask.subscribe(dirRemove));

	//Timer
	npos::driver::emulator::SystemTick systemTick;
	npos::driver::task::TimerStatic<16> timerTask(TIMER_TASK_PRIORITY, systemTick, systemBus);
	assert(scheduler.addTask(timerTask));
	assert(systemBus.addPort(timerTask));

	//Filesystem
	npos::driver::emulator::Flash flash;
	npos::driver::emulator::ICache icache;
	npos::littlefs::task::LittlefsStatic<32, 8> filesystemTask(FILESYSTEM_TASK_PRIORITY, systemBus, flash, &icache);
	assert(scheduler.addTask(filesystemTask));
	assert(systemBus.addPort(filesystemTask));

	//Uart
	npos::driver::InterruptServiceTaskStatic<16, 16, 1> uartTask(UART_TASK_PRIORITY, systemBus);
	assert(scheduler.addTask(uartTask));
	assert(systemBus.addPort(uartTask));

	npos::driver::emulator::ConsoleUart uart;
	npos::driver::InterruptService::InterruptQueue<16> uartInterruptQueue;
	npos::driver::service::UartInterrupt uartService(uartTask, uartInterruptQueue, uart, "uart0");
	assert(uartTask.subscribe(uartService));

	//Cli
	npos::console::task::TerminalStatic<16, 32, 64, 16> terminalTask(CLI_TASK_PRIORITY, systemBus, "uart0");
	assert(scheduler.addTask(terminalTask));
	assert(systemBus.addPort(terminalTask));

	npos::console::program::Cat cat(terminalTask);
	assert(terminalTask.addProgram(cat));

	npos::console::program::Cd cd(terminalTask);
	assert(terminalTask.addProgram(cd));

	npos::console::program::Date date(terminalTask, "rtc");
	assert(terminalTask.addProgram(date));

	npos::console::program::Echo echo(terminalTask);
	assert(terminalTask.addProgram(echo));

	npos::console::program::Hexdump hexdump(terminalTask);
	assert(terminalTask.addProgram(hexdump));

	npos::console::program::Ls ls(terminalTask);
	assert(terminalTask.addProgram(ls));

	npos::console::program::Mkdir mkdir(terminalTask);
	assert(terminalTask.addProgram(mkdir));

	npos::console::program::Pwd pwd(terminalTask);
	assert(terminalTask.addProgram(pwd));

	npos::console::program::Random random(terminalTask);
	assert(terminalTask.addProgram(random));

	npos::mdlwr::console::program::Rm rm(terminalTask);
	assert(terminalTask.addProgram(rm));

	npos::mdlwr::console::program::Mv mv(terminalTask);
	assert(terminalTask.addProgram(mv));

	npos::mdlwr::console::program::Cp cp(terminalTask);
	assert(terminalTask.addProgram(cp));

	npos::console::program::Rmdir rmdir(terminalTask);
	assert(terminalTask.addProgram(rmdir));

	npos::console::program::Touch touch(terminalTask);
	assert(terminalTask.addProgram(touch));

	npos::mdlwr::console::program::Sha256sum sha256sum(terminalTask);
	assert(terminalTask.addProgram(sha256sum));

	scheduler.start();
	return 0;
}
