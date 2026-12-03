# npos

A small cooperative operating system framework for microcontrollers, written in C++17 with
[ETL](https://www.etlcpp.com/) (no dynamic allocation). Hardware is reached through HAL interfaces,
which are replaced by an emulator when running on a PC.

Full documentation (Polish) is in [docs](docs): build it with `make -C docs`,
the result is `docs/manual.pdf`. Sources are the `*.roff` chapters in [docs/source](docs/source).

## Libraries

The system is split into libraries, each in its own `npos-<name>` directory and included as
`<libnpos/<name>/<module>/File.hpp>`. The namespace follows the path, e.g. `libnpos/sys/fs/Api.hpp`
declares `npos::sys::fs::api`.

| Library | Namespace | Purpose |
|---|---|---|
| `npos-kernel` | `npos::kernel` | `nps`: cooperative scheduler and tasks. `ipc`: messages, `Oid` addressing, services, `ServiceTask`, `SystemBus`, `FsmService`. `Kernel`/`KernelStatic`: a bus and a scheduler together |
| `npos-sys` | `npos::sys` | The API of the system: messages and functions for devices (`dev`), files (`fs`) and logs (`log`). It has no implementation of them |
| `npos-driver` | `npos::driver` | HAL interfaces, services of the devices (LED, RTC, backup registers, UART polling/interrupt, hash), `InterruptService`, timer, idle and watchdog tasks |
| `npos-littlefs` | `npos::littlefs` | The filesystem task based on littlefs and the HAL of the flash and its cache |
| `npos-console` | `npos::console` | Terminal task (line editing, history, logs), programs (`cat`, `echo`, `ls`, ...) and text utilities |
| `npos-mdlwr` | `npos::mdlwr` | Middleware: services doing `cp`/`mv`/`rm` like operations and the file hash on top of the `fs` and `dev` messages (`mdlwr/fs`, `mdlwr/dev`) and the terminal programs `cp`, `mv`, `rm`, `sha256sum` built on them (`mdlwr/console/program`) |
| `npos-driver-emulator` | `npos::driver::emulator` | HAL implementations for running on a PC |
| `npos` | `npos` | The old, monolithic version, still built for code that is not moved yet. `npos/libnpos/Version.hpp` holds the version of the whole system |

Dependencies, from the application side:

```
npos-driver-emulator -> npos-driver, npos-littlefs
npos-mdlwr           -> npos-console, npos-driver
npos-console, npos-littlefs, npos-driver -> npos-sys -> npos-kernel
```

A service that only uses devices, files and logs needs just `npos-sys` and `npos-kernel`: it does not know which
driver, filesystem or terminal answers. A program links the libraries from the dependent to the dependency, e.g.
`-lnpos-mdlwr -lnpos-console -lnpos-littlefs -lnpos-driver -lnpos-driver-emulator -lnpos-sys -lnpos-kernel -llittlefs`.

Implementations are in `.cpp` files. Headers keep thin interfaces (`Bus`, `Port`, HAL), plain data (messages, `Oid`,
`MessageStore`), `Idle` and `Watchdog`, and thin `...Static` templates (`SchedulerStatic`, `SystemBusStatic`, `ServiceTaskStatic`,
`LittlefsStatic`, `TerminalStatic`, `TimerStatic`, ...) which own the buffers as `etl::array`. The non-template classes take them
as `etl::span` or `...Int` containers.

## Concepts

- A **task** is run by the scheduler; a `ServiceTask` is a task, a bus port and the `Service::Api` of its services.
- A **service** handles `ipc::Message`s. Objects that can fail (open devices, files, directories) are addressed by `Oid` = (port, service).
- Requests to an `Oid` go straight to the owner; only opening a device by name is a broadcast.
- Containers, queues and pools are never allocated by the library, they are always provided by the user.

## Building and testing

```sh
make            # builds libraries, runs all unit tests (CppUTest), builds the examples
```

Every library has its own `tests` directory (`tests/<module>/<Module>.test.cpp`) which forms one test program,
`testnpos-<name>`. Mocks are in `tests/mock` of the library and cover only what its tests need. Test file names must be unique
in the whole library, so a letter-suffix is added on a clash (e.g. `ApiDev.test.cpp`, `ApiFs.test.cpp`).
New test directories must be listed in the `tests/Makefile` of the library. A failing test fails the build.
Output of the emulator is silent unless `verbose` is passed to a mock (the examples do that).

## Building a system

```cpp
static constexpr npos::kernel::nps::Task::Priority DEVICE_TASK_PRIORITY = 2;
static constexpr npos::kernel::nps::Task::Priority USER_TASK_PRIORITY = 1;

//kernel
npos::kernel::KernelStatic<16, 64, 16> kernel(0);   //set the max port list size, memory pool size, max task list size and start port ID
auto& scheduler = kernel.getScheduler();
auto& systemBus = kernel.getBus();

//Devices
npos::kernel::ipc::ServiceTaskStatic<16, 16, 1> deviceTask(DEVICE_TASK_PRIORITY, systemBus); //set request and response queue size and max service list
assert(scheduler.addTask(deviceTask)); //check that scheduler adds task
assert(systemBus.addPort(deviceTask)); //check that system bus register task

npos::driver::emulator::Rtc rtc;
npos::driver::service::RtcClock rtcService(deviceTask, rtc, "clock");
assert(deviceTask.subscribe(rtcService)); //check that task subscribes service

//user app
npos::kernel::ipc::ServiceTaskStatic<16, 16, 1> userTask(USER_TASK_PRIORITY, systemBus);
assert(scheduler.addTask(userTask));
assert(systemBus.addPort(userTask));

UserApplication userApp(userTask, "clock");
assert(userTask.subscribe(userApp));

scheduler.start();
```

`KernelStatic` can be replaced by a `SchedulerStatic<16>` and a `SystemBusStatic<16, 64>` created separately,
as the examples do.

## Logging

Logging belongs to `npos-sys` (`sys::log`), the `kernel` has no knowledge of it:

```cpp
sys::log::api::syslog(*this, sys::log::WARNING) << "voltage " << 12 << sys::log::endl;
```

`sys::log::LogStream` collects up to 128 characters and `sys::log::endl` sends a `sys::log::msg::Syslog`
message (level, sender `Oid`, text) to `sys::log::api::recipient`, which the terminal sets when it is initialized.
Without a recipient the message is a broadcast to every port that accepts it. A log without `endl` is not sent.
`sys::log::api::registerName()` lets a service give the name that is printed instead of the port and service numbers.
The message types are in the `CLI_MESSAGE_TYPE` range for historical reasons.

## Console

The terminal (`npos-console`) runs on a transciever device. It supports
line editing (arrows, Home, End, Delete, Ctrl-A/E/U/C), a 5 line history and prints logs above the edited line
(`Terminal::setLogLevel()` sets the minimum level, INFO by default). The terminal is a task of its own and the `Api` of its programs;
the log text is copied into a pool slot on receive, because the sender's buffer exists only during the call.
Programs: `cat`, `echo` (with `>` and `>>`), `touch`, `ls`, `cd`, `pwd`, `mkdir`, `rm`, `rmdir`, `hexdump`, `random <size> [> | >> <file>]`
(random bytes as hex or raw into a file) and `date [-s YYYY-MM-DD [HH:MM[:SS]]]` (talks to the clock device
given to the program, "clock" or "rtc" in the examples). Paths are at most 64 characters.

`npos-mdlwr` adds `cp [-r]`, `mv`, `rm [-rf]` (it replaces the simple `rm`) and `sha256sum`. Their services
(`mdlwr::fs::service::*`, `mdlwr::dev::service::FileHash`) must run in a different task than the terminal, because the
requests are broadcasts matched by the type of the message.

Try it: `./bin/Pc32/debug/cli.elf` or `./bin/Pc32/debug/cli-mdlwr.elf` (input comes from stdin, so pace piped commands with short pauses).

## Middleware

`npos-mdlwr` turns a series of elementary requests into one request and one response with a status.
The application sends a single message and the service, a state machine (`mdlwr::fs::service::Operation`), talks to the filesystem.

| Message (API) | Meaning |
|---|---|
| `fs::msg::file::Copy` (`fs::api::file::copy`) | copy a file, an existing destination is overwritten |
| `fs::msg::file::Move` (`fs::api::file::move`) | move a file, an existing destination is removed |
| `fs::msg::file::Read`, `Write` (`fs::api::file::read`, `write`) | read a whole file to a buffer, write a buffer to a file (also appending) |
| `fs::msg::dir::Count` (`fs::api::dir::count`) | count the entries of a directory |
| `fs::msg::dir::Copy`, `Move`, `Remove` (`fs::api::dir::*`) | copy, move and remove a directory with everything inside |
| `dev::msg::FileHash` (`dev::api::fileHash`) | hash of a file counted on the hash device |

A service handles one request at a time and answers `BUSY` to the others. Services needing a buffer take an `etl::span`,
`file::CopyStatic<N>` and `dev::service::FileHashStatic<N>` own it. The status of an answer is `mdlwr::fs::msg::Status`.

## Examples

`examples/` contains `blinking-led`, `get-time`, `compute-hash`, `uart-read-write`, `filesystem`, `dual-system`, `cli` and `cli-mdlwr`.
Programs are built from the top level directory (`make programs`); the libraries they link are listed in `required_libraries`
of their `Makefile`. The hash of the emulator is a dummy, so `sha256sum` in `cli-mdlwr` prints zeros.
