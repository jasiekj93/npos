/**
 * @file Kernel.test.cpp
 * @author Adrian Szczepanski
 * @date 03-12-2026
 */

#include "mock/FakePort.hpp"
#include "mock/FakeTask.hpp"

#include <libnpos/kernel/Kernel.hpp>

#include <CppUTest/TestHarness.h>

TEST_GROUP(Kernel)
{
    mock::FakePort port;
    mock::FakeTask::Log processLog;
    mock::FakeTask task{1, 7, processLog};
};

TEST(Kernel, ExposesTheBusAndSchedulerItWasGiven)
{
    npos::kernel::ipc::SystemBusStatic<2, 2> bus(10);
    npos::kernel::nps::SchedulerStatic<2> scheduler;
    npos::kernel::Kernel kernel(bus, scheduler);

    POINTERS_EQUAL(&bus, &kernel.getBus());
    POINTERS_EQUAL(&scheduler, &kernel.getScheduler());
}

TEST(Kernel, StaticKernelOwnsWorkingBus)
{
    npos::kernel::KernelStatic<2, 2, 2> kernel(10);

    CHECK_TRUE(kernel.getBus().addPort(port));

    CHECK_EQUAL(10, port.getId());
}

TEST(Kernel, StaticKernelOwnsWorkingScheduler)
{
    npos::kernel::KernelStatic<2, 2, 1> kernel(10);

    CHECK_TRUE(kernel.getScheduler().addTask(task));
    CHECK_TRUE(kernel.getScheduler().full());
    CHECK_FALSE(kernel.getScheduler().isRunning());
}
