/**
 * @file Scheduler.cpp
 * @author Adrian Szczepanski
 * @date 15-09-2026
 */

#include "Scheduler.hpp"

#include <etl/algorithm.h>

using namespace npos::kernel::nps;

Scheduler::Scheduler(TaskListInt& taskList)
    : taskList(taskList)
    , runningFlag(false)
    , succesor(nullptr)
    , idleTask(nullptr)
    , watchdogTask(nullptr)
{
}

void Scheduler::start()
{
    initialize();

    runningFlag = true;

    while(runningFlag)
    {
        processWatchdog();

        if(not scheduleTasks())
        {
            if(succesor)
            {
                if(not succesor->scheduleTasks())
                    processIdle();
            }
            else
                processIdle();
        }
    }
}

bool Scheduler::addTask(Task& task)
{
    if(taskList.full())
        return false;

    taskList.push_back(&task);
    return true;
}

bool Scheduler::scheduleTasks()
{
    for(auto& task : taskList)
    {
        if(task->isReady())
        {
            task->process();
            return true;
        }
    }

    return false;
}

void Scheduler::initializeTasks()
{
    etl::sort(taskList.begin(), taskList.end(), CompareTasks{});

    for(auto& task : taskList)
        task->initialize();
}

void Scheduler::initialize()
{
    initializeTasks();

    if(succesor)
        succesor->initializeTasks();

    if(watchdogTask)
        watchdogTask->initialize();

    if(idleTask)
        idleTask->initialize();
}

void Scheduler::processIdle()
{
    if(idleTask and idleTask->isReady())
        idleTask->process();
}

void Scheduler::processWatchdog()
{
    if(watchdogTask and watchdogTask->isReady())
        watchdogTask->process();
}
