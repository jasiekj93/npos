/**
 * @file Cat.cpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include "Cat.hpp"

using namespace npos;
using namespace npos::console::program;

Cat::Cat(Api& api)
    : Program(api, "cat", "cat <file> - print file contents")
{
}

void Cat::start(Host& terminal, etl::string_view args)
{
    host = &terminal;
    auto rest = args;
    auto name = utils::text::token(rest);

    if(name.empty())
    {
        host->print("usage: cat <file>\r\n");
        return host->exit(*this, 1);
    }

    if(not utils::text::resolve(host->getWorkingDirectory(), name, path))
    {
        host->print("cat: path too long\r\n");
        return host->exit(*this, 1);
    }

    exitCode = 0;
    offset = length = 0;
    waiting = false;
    state = State::OPENING;
    sys::fs::api::file::open(*this, etl::string_view(path.c_str(), path.size()), sys::fs::Flags::READ_ONLY);
}

void Cat::resume()
{
    if(waiting)
        print();
}

void Cat::handleResponse(kernel::ipc::Message& message)
{
    switch(message.type)
    {
    case sys::fs::msg::Type::FILE_OPEN:
        return onOpen(static_cast<sys::fs::msg::file::Open&>(message));
    case sys::fs::msg::Type::FILE_READ:
        return onRead(static_cast<sys::fs::msg::file::Read&>(message));
    case sys::fs::msg::Type::FILE_CLOSE:
        return onClose();
    default:
        return;
    }
}

void Cat::onOpen(sys::fs::msg::file::Open& response)
{
    if(state != State::OPENING)
        return;

    if(response.getStatus() != sys::fs::msg::Status::SUCCESS)
        return finish(response.getStatus());

    file = response.getOpened();
    state = State::READING;
    readNext();
}

void Cat::onRead(sys::fs::msg::file::Read& response)
{
    if(state != State::READING)
        return;

    if(response.getStatus() != sys::fs::msg::Status::SUCCESS)
    {
        report(response.getStatus());
        return close();
    }

    length = response.getOutputLength();
    offset = 0;

    if(length == 0)
        return close();

    print();
}

void Cat::onClose()
{
    if(state == State::CLOSING)
    {
        state = State::IDLE;
        host->exit(*this, exitCode);
    }
}

void Cat::print()
{
    offset += host->print(etl::string_view(reinterpret_cast<const char*>(buffer) + offset, length - offset));

    waiting = offset < length;
    if(not waiting)
        readNext();
}

void Cat::readNext()
{
    sys::fs::api::file::read(*this, file, sizeof(buffer), etl::span<uint8_t>(buffer, sizeof(buffer)));
}

void Cat::close()
{
    state = State::CLOSING;
    sys::fs::api::file::close(*this, file);
}

void Cat::finish(sys::fs::msg::Status status)
{
    report(status);
    state = State::IDLE;
    host->exit(*this, exitCode);
}

void Cat::report(sys::fs::msg::Status status)
{
    exitCode = 1;
    host->print("cat: ");
    host->print(etl::string_view(path.c_str(), path.size()));
    host->print(": ");
    host->print(utils::text::describe(status));
    host->print("\r\n");
}
