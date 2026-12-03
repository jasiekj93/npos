#pragma once

/**
 * @file Scheduler.hpp
 * @author Adrian Szczepanski
 * @date 15-09-2026
 */

#include <etl/vector.h>

#include <libnpos/kernel/nps/Task.hpp>

namespace npos::kernel::nps
{
    class SchedulerSuccessor
    {
    public:
        virtual ~SchedulerSuccessor() = default;

        virtual bool scheduleTasks() = 0;
        virtual void initializeTasks() = 0;
    };


    class Scheduler : public SchedulerSuccessor
    {
    public:
        using TaskListInt = etl::ivector<Task*>;

        template<size_t N>
        using TaskList = etl::vector<Task*, N>;

        explicit Scheduler(TaskListInt& taskList);

        void start();
        bool addTask(Task& task);

        bool scheduleTasks() override;
        void initializeTasks() override;

        inline void setSuccesor(SchedulerSuccessor& ss) { succesor = &ss; }
        inline void setIdleTask(Task& task) { idleTask = &task; }
        inline void setWatchdogTask(Task& task) { watchdogTask = &task; }
        inline void stop() { runningFlag = false; }
        inline bool full() const { return taskList.full(); }
        inline bool isRunning() const { return runningFlag; }

    protected:
        void initialize();
        void processIdle();
        void processWatchdog();

    private:
        TaskListInt& taskList;
        bool runningFlag;
        SchedulerSuccessor* succesor;
        Task* idleTask;
        Task* watchdogTask;
    };

    template<size_t MAX_TASKS>
    class SchedulerStatic : public Scheduler
    {
    public:
        SchedulerStatic() : Scheduler(taskListStatic) {}
    
    private:
        TaskList<MAX_TASKS> taskListStatic;
    };
}