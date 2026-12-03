# npos

A small cooperative operating system framework for microcontrollers, written in C++17 with
[ETL](https://www.etlcpp.com/) (no dynamic allocation). Hardware is reached through HAL interfaces,
which are replaced by an emulator when running on a PC.

Full documentation (Polish) is in [docs](docs): build it with `make -C docs`,
the result is `docs/manual.pdf`. Sources are the `*.roff` chapters in [docs/source](docs/source).

## Libraries

Four libraries are built by the top level `Makefile`.

| Library | Purpose |
|---|---|
| `npos` | The core, header only, in `npos/libnpos/<module>` (see modules below) |
| `npos-mdlwr` | Middleware: services doing `cp`/`mv`/`rm` like operations on the `fs` task (`mdlwr/fs/msg`, `mdlwr/fs/service`) and the terminal programs `cp`, `mv`, `rm`, `sha256sum` built on them (`mdlwr/console/program`) |
| `npos-driver-emulator` | HAL implementations for running on a PC |

Modules of `npos`, included as `<libnpos/<module>/File.hpp>`:

| Module | Purpose |
|---|---|
| `nps` | Cooperative scheduler, tasks, idle and watchdog hooks |
| `ipc` | Messages, `Oid` addressing, services, `ServiceTask`, `SystemBus`, `FsmService` |
| `dev` | Device services (LED, RTC, backup registers, UART polling/interrupt, hash), timer, idle, watchdog |
| `fs` | File and directory messages (including `mkdir`) and the littlefs based `Littlefs` task |
| `cli` | Terminal task (line editing, history, logs), programs, logging (`cli::api::syslog`) |

## Concepts

- A **task** is run by the scheduler; a `ServiceTask` is a task, a bus port and the `Service::Api` of its services.
- A **service** handles `ipc::Message`s. Objects that can fail (open devices, files, directories) are addressed by `Oid` = (port, service).
- Requests to an `Oid` go straight to the owner; only opening a device by name is a broadcast.
- Containers, queues and pools are never allocated by the library, they are always provided by the user.

## Building and testing

```sh
make            # builds libraries, runs all unit tests (CppUTest), builds the examples
```

Unit tests of the core live in `npos/tests/<module>/` as `<Module>.test.cpp` and form one test program;
`npos-driver-emulator` have their own `tests`. Mocks are in `tests/mock`. Test file names must be unique
in the whole library, so a letter-suffix is added on a clash (e.g. `ApiDev.test.cpp`, `ApiFs.test.cpp`).
New test directories must be listed in `npos/tests/Makefile`. A failing test fails the build.
Output of the emulator is silent unless `verbose` is passed to a mock (the examples do that).

## Building a system

```cpp
static constexpr npos::nps::Task::Priority DEVICE_TASK_PRIORITY = 2;
static constexpr npos::nps::Task::Priority USER_TASK_PRIORITY = 1;

//kernel
npos::nps::SchedulerStatic<16> scheduler;           //set the max task list size
npos::ipc::SystemBusStatic<16, 64> systemBus(0);    //set the max port list size, memory pool size and start port ID

//Devices
npos::ipc::ServiceTaskStatic<16, 16, 1> deviceTask(DEVICE_TASK_PRIORITY, systemBus); //set request and response queue size and max service list
assert(scheduler.addTask(deviceTask)); //check that scheduler adds task
assert(systemBus.addPort(deviceTask)); //check that system bus register task

npos::driver::emulator::Rtc rtc;
npos::dev::service::RtcClock rtcService(deviceTask, rtc, "clock");
assert(deviceTask.subscribe(rtcService)); //check that task subscribes service

//user app
npos::ipc::ServiceTaskStatic<16, 16, 1> userTask(USER_TASK_PRIORITY, systemBus);
assert(scheduler.addTask(userTask));
assert(systemBus.addPort(userTask));

UserApplication userApp(userTask, "clock");
assert(userTask.subscribe(userApp));

scheduler.start();
```
## Logging

Logging belongs to the `cli` module, the `ipc` module has no knowledge of it:

```cpp
cli::api::syslog(*this, cli::log::WARNING) << "voltage " << 12 << cli::log::endl;
```

`cli::utils::LogStream` collects up to 128 characters and `cli::log::endl` broadcasts a `cli::msg::Syslog`
message (level, sender `Oid`, text) to every port that accepts it, i.e. the terminal. A log without `endl` is not sent.

## CLI

With `config.cli = true` the terminal runs on a transciever device (`config.terminalDevice`). It supports
line editing (arrows, Home, End, Delete, Ctrl-A/E/U/C), a 5 line history and prints logs above the edited line
(`Terminal::setLogLevel()` sets the minimum level, INFO by default). The terminal is a task of its own and the `Api` of its programs;
the log text is copied into a pool slot on receive, because the sender's buffer exists only during the call.
Programs: `cat`, `echo` (with `>` and `>>`), `touch`, `ls`, `cd`, `pwd`, `mkdir`, `random <size> [> | >> <file>]`
(random bytes as hex or raw into a file) and `date [-s YYYY-MM-DD [HH:MM[:SS]]]` (talks to the clock device
`config.clockDevice`, "clock" by default). Paths are at most 64 characters.

Try it: `./bin/Pc32/debug/cli.elf` (input comes from stdin, so pace piped commands with short pauses).

## Examples

`examples/` contains `blinking-led`, `get-time`, `compute-hash`, `uart-read-write`, `filesystem`, `dual-system` and `cli`.
