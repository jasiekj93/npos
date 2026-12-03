/**
 * @file Terminal.cpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include "Terminal.hpp"

#include <cstring>

#include <etl/algorithm.h>
#include <etl/to_string.h>

#include <libnpos/Version.hpp>

namespace npos::console::task
{
    Terminal::Terminal(Priority priority, MessageQueueInt& requestQueue, MessageQueueInt& responseQueue, PayloadPoolInt& payloads,
        ProgramListInt& programs, RegisteredNamesInt& names, kernel::ipc::Bus& bus, etl::string_view deviceName)
        : kernel::nps::Task(priority)
        , requestQueue(requestQueue)
        , responseQueue(responseQueue)
        , payloads(payloads)
        , programs(programs)
        , names(names)
        , bus(bus)
        , deviceName(deviceName)
        , logLevel(sys::log::Level::INFO)
    {
    }

    bool Terminal::addProgram(Program& program)
    {
        if(programs.full())
            return false;

        auto id = programs.size();
        programs.push_back(&program);
        program.setId(id);
        return true;
    }

    bool Terminal::accepts(kernel::ipc::Message::Type type) const
    {
        if(type == sys::log::msg::SYSLOG or type == sys::log::msg::REGISTER_NAME)
            return true;
        else if(running)
            return running->acceptsRequest(type);
        else
            return false;
    }

    void Terminal::receiveRequest(const kernel::ipc::Message& message)
    {
        auto& request = const_cast<kernel::ipc::Message&>(message);

        if(request.type == sys::log::msg::SYSLOG)
        {
            if(not storeLog(request))
                return bus.release(&request);

            if(requestQueue.full())
            {
                payloads.release(request.input.data);
                return bus.release(&request);
            }

            return requestQueue.push(&request);
        }

        if(requestQueue.full())
            return bus.release(&request);

        return requestQueue.push(&request);
    }

    void Terminal::receiveResponse(const kernel::ipc::Message& message)
    {
        auto& response = const_cast<kernel::ipc::Message&>(message);

        if(response.sender.portId != getId() or responseQueue.full())
            return bus.release(&response);

        responseQueue.push(&response);
    }

    void Terminal::handleUnknownRequest(kernel::ipc::Message& message)
    {
        message.output.status = kernel::ipc::Message::STATUS_MESSAGE_NOT_SUPPORTED;
        bus.respond(message);
    }

    void Terminal::initialize()
    {
        sys::log::api::recipient = { getId(), 0 };
        // Kept in the output buffer until the device is opened.
        printGreeting();

        sys::dev::msg::Open request(deviceName);
        request.sender.portId = getId();
        bus.send(request);
    }

    bool Terminal::isReady() const
    {
        return not requestQueue.empty() or not responseQueue.empty();
    }

    void Terminal::process()
    {
        if(not responseQueue.empty())
        {
            auto message = responseQueue.front();
            handleResponse(*message);
            responseQueue.pop();
            bus.release(message);
        }
        else if(not requestQueue.empty())
        {
            auto message = requestQueue.front();
            handleRequest(*message);

            if(message->type == sys::log::msg::SYSLOG)
                payloads.release(message->input.data);

            requestQueue.pop();
            bus.release(message);
        }
    }

    void Terminal::send(kernel::ipc::Service& sender, kernel::ipc::Message& message)
    {
        message.sender = sender.getOid();
        bus.send(message);
    }

    void Terminal::respond(kernel::ipc::Message& message)
    {
        bus.respond(message);
    }

    size_t Terminal::print(etl::string_view output)
    {
        size_t accepted = 0;

        for(auto c : output)
        {
            bool expand = (c == '\n' and lastOutput != '\r');

            if(pending.available() < (expand ? 2u : 1u))
                break;

            if(expand)
                pending.push_back('\r');

            pending.push_back(static_cast<uint8_t>(c));
            lastOutput = c;
            accepted++;
        }

        flush();
        return accepted;
    }

    void Terminal::exit(Program& program, int)
    {
        if(running != &program)
            return;

        running = nullptr;
        prompt();
    }

    etl::string_view Terminal::getWorkingDirectory() const
    {
        return etl::string_view(cwd.c_str(), cwd.size());
    }

    bool Terminal::setWorkingDirectory(etl::string_view path)
    {
        if(path.empty() or path.front() != '/' or path.size() > utils::text::MAX_PATH)
            return false;

        cwd.assign(path.data(), path.size());
        return true;
    }

    bool Terminal::storeLog(kernel::ipc::Message& message)
    {
        if(not message.input.data or message.input.size > payloads.max_item_size() or payloads.full())
            return false;

        auto slot = payloads.allocate<uint8_t>();
        std::memcpy(slot, message.input.data, message.input.size);
        message.input.data = slot;
        return true;
    }

    void Terminal::handleRequest(kernel::ipc::Message& message)
    {
        if(message.type == sys::log::msg::Type::SYSLOG)
            onLogRequest(message);
        else if(message.type == sys::log::msg::Type::REGISTER_NAME)
            onRegisterNameRequest(static_cast<sys::log::msg::RegisterName&>(message));
        else if(running and running->acceptsRequest(message.type))
            running->handleRequest(message);
    }

    void Terminal::handleResponse(kernel::ipc::Message& message)
    {
        if(message.type == sys::dev::msg::Type::OPEN and not opened)
            onOpenResponse(static_cast<sys::dev::msg::Open&>(message));
        else if(message.type == sys::dev::msg::Type::TRANSCIEVER)
            onTranscieverResponse(static_cast<sys::dev::msg::Transciever&>(message));
        else if(running)
            running->handleResponse(message);
    }

    void Terminal::onOpenResponse(sys::dev::msg::Open& response)
    {
        if(response.getStatus() != sys::dev::msg::Open::Status::SUCCESS)
            return;

        device = response.getOpened();
        opened = true;

        prompt();
        startRead();
    }

    void Terminal::printGreeting()
    {
        if(customGreetings.has_value())
        {
            print(customGreetings.value());
            return;
        }

        etl::string<GREETING_SIZE> text("\r\nWelcome to npos ");

        etl::to_string(static_cast<unsigned>(VERSION.major), text, true);
        text.push_back('.');
        etl::to_string(static_cast<unsigned>(VERSION.minor), text, true);
        text.push_back('.');
        etl::to_string(static_cast<unsigned>(VERSION.patch), text, true);
        text.append("\r\nType 'help' to list the available programs.\r\n");

        print(etl::string_view(text.data(), text.size()));
    }

    void Terminal::onTranscieverResponse(sys::dev::msg::Transciever& response)
    {
        bool success = response.getStatus() == sys::dev::msg::Transciever::SUCCESS;

        if(response.getOperation() == sys::dev::msg::Transciever::READ)
        {
            if(success)
            {
                readErrors = 0;
                for(size_t i = 0; i < response.getOutputLength(); i++)
                    onByte(rxBuffer[i]);
                startRead();
            }
            else if(++readErrors < MAX_READ_ERRORS)
                startRead();
        }
        else
        {
            writing = false;
            flush();

            if(not writing and running)
                running->resume();
        }
    }

    void Terminal::onRegisterNameRequest(sys::log::msg::RegisterName& request)
    {
        auto sender = request.sender;
        auto name = request.getName();

        for(auto& entry : names)
        {
            if(entry.first == sender)
            {
                entry.second = name;
                return bus.respond(request.setStatus(sys::log::msg::RegisterName::SUCCESS));
            }
        }

        if(names.full())
            return bus.respond(request.setStatus(sys::log::msg::RegisterName::NO_MEMORY));

        names.push_back(etl::pair<kernel::ipc::Oid, etl::string_view>(sender, name));
        bus.respond(request.setStatus(sys::log::msg::RegisterName::SUCCESS));
    }

    void Terminal::printSender(kernel::ipc::Oid oid)
    {
        for(auto& entry : names)
        {
            if(entry.first == oid)
            {
                print(entry.second);
                return;
            }
        }

        print(utils::text::printOid(oid));
    }

    void Terminal::onLogRequest(kernel::ipc::Message& message)
    {
        auto& request = static_cast<sys::log::msg::Syslog&>(message);

        if(not message.input.data)
            return;

        if(request.getLevel() < logLevel)
            return;

        if(promptShown)
            print("\r\x1b[K");

        print("[");
        printSender(request.getSender());
        print(" ");
        print(utils::text::syslogLevel(request.getLevel()));
        if(request.getOverflow())
            print("!!!");
        print("] ");
        print(request.getMessage());
        print("\r\n");

        if(promptShown)
            redraw();
    }

    void Terminal::onByte(uint8_t c)
    {
        if(running)
        {
            escape = Escape::NONE;
            return;
        }

        switch(escape)
        {
        case Escape::ESC:
            if(c == '[')
            {
                escape = Escape::CSI;
                param = 0;
                afterSeparator = false;
            }
            else
                escape = (c == 'O') ? Escape::SS3 : Escape::NONE;
            return;

        case Escape::SS3:
            escape = Escape::NONE;
            return onSequence(c, 0);

        case Escape::CSI:
            if(c >= '0' and c <= '9')
            {
                if(not afterSeparator)
                    param = param * 10 + (c - '0');
            }
            else if(c == ';')
                afterSeparator = true;
            else if(c >= 0x40 and c <= 0x7e)
            {
                escape = Escape::NONE;
                onSequence(c, param);
            }
            return;

        case Escape::NONE:
            break;
        }

        bool skipLineFeed = (c == '\n' and lastInput == '\r');
        lastInput = c;

        if(skipLineFeed)
            return;

        switch(c)
        {
        case 0x1b: escape = Escape::ESC; break;
        case '\r':
        case '\n': enter(); break;
        case 0x7f:
        case 0x08: backspace(); break;
        case 0x01: moveTo(0); break;
        case 0x05: moveTo(line.size()); break;
        case 0x15: replaceLine(etl::string_view()); break;
        case 0x03:
            print("^C\r\n");
            prompt();
            break;
        default:
            if(c >= 0x20 and c < 0x7f)
                insert(static_cast<char>(c));
            break;
        }
    }

    void Terminal::onSequence(uint8_t final, size_t number)
    {
        switch(final)
        {
        case 'A': return historyPrevious();
        case 'B': return historyNext();
        case 'C': return moveTo(cursor + 1);
        case 'D': return moveTo(cursor > 0 ? cursor - 1 : 0);
        case 'H': return moveTo(0);
        case 'F': return moveTo(line.size());
        case '~':
            if(number == 1 or number == 7)
                moveTo(0);
            else if(number == 4 or number == 8)
                moveTo(line.size());
            else if(number == 3)
                erase();
            return;
        default:
            return;
        }
    }

    void Terminal::insert(char c)
    {
        if(line.full())
            return;

        if(cursor == line.size())
        {
            line.push_back(c);
            cursor++;
            print(etl::string_view(&c, 1));
        }
        else
        {
            line.insert(line.begin() + cursor, c);
            cursor++;
            redraw();
        }

        historyIndex = -1;
    }

    void Terminal::backspace()
    {
        if(cursor == 0)
            return;

        cursor--;
        erase();
    }

    void Terminal::erase()
    {
        if(cursor >= line.size())
            return;

        line.erase(line.begin() + cursor);
        historyIndex = -1;
        redraw();
    }

    void Terminal::moveTo(size_t position)
    {
        if(position > line.size())
            position = line.size();

        if(position < cursor)
            move(cursor - position, 'D');
        else if(position > cursor)
            move(position - cursor, 'C');

        cursor = position;
    }

    void Terminal::move(size_t count, char direction)
    {
        etl::string<12> sequence("\x1b[");
        char digits[8];
        size_t length = 0;

        for(; count > 0 and length < sizeof(digits); count /= 10)
            digits[length++] = static_cast<char>('0' + count % 10);

        while(length > 0)
            sequence.push_back(digits[--length]);

        sequence.push_back(direction);
        print(etl::string_view(sequence.c_str(), sequence.size()));
    }

    void Terminal::redraw()
    {
        print("\r");
        printPrompt();
        print(etl::string_view(line.c_str(), line.size()));
        print("\x1b[K");

        if(cursor < line.size())
            move(line.size() - cursor, 'D');
    }

    void Terminal::replaceLine(etl::string_view text)
    {
        line.assign(text.data(), text.size());
        cursor = line.size();
        redraw();
    }

    void Terminal::historyPrevious()
    {
        if(historyIndex + 1 >= static_cast<int>(historyCount))
            return;

        if(historyIndex < 0)
            draft = line;

        historyIndex++;
        replaceLine(etl::string_view(history[historyIndex].c_str(), history[historyIndex].size()));
    }

    void Terminal::historyNext()
    {
        if(historyIndex < 0)
            return;

        historyIndex--;

        if(historyIndex < 0)
            replaceLine(etl::string_view(draft.c_str(), draft.size()));
        else
            replaceLine(etl::string_view(history[historyIndex].c_str(), history[historyIndex].size()));
    }

    void Terminal::remember()
    {
        if(line.empty() or (historyCount > 0 and history[0] == line))
            return;

        for(size_t i = HISTORY_SIZE - 1; i > 0; i--)
            history[i] = history[i - 1];

        history[0] = line;

        if(historyCount < HISTORY_SIZE)
            historyCount++;
    }

    void Terminal::enter()
    {
        print("\r\n");
        promptShown = false;
        remember();
        historyIndex = -1;
        execute();
    }

    void Terminal::execute()
    {
        auto rest = etl::string_view(line.c_str(), line.size());
        auto command = utils::text::token(rest);

        if(command.empty())
            return prompt();

        if(command == "help")
            return help();

        if(command == "clear")
        {
            print("\x1b[2J\x1b[H");
            return prompt();
        }

        for(auto program : programs)
        {
            if(program->getName() == command)
            {
                running = program;
                return program->start(*this, rest);
            }
        }

        print(command);
        print(": command not found\r\n");
        prompt();
    }

    void Terminal::help()
    {
        print("help - list commands\r\nclear - clear screen\r\n");

        for(auto program : programs)
        {
            print(program->getDescription());
            print("\r\n");
        }

        prompt();
    }

    void Terminal::prompt()
    {
        line.clear();
        cursor = 0;
        promptShown = true;
        printPrompt();
    }

    void Terminal::printPrompt()
    {
        if(customPrompt.has_value())
            print(customPrompt.value());
        else
            print("npos:");

        print(etl::string_view(cwd.c_str(), cwd.size()));
        print("> ");
    }

    void Terminal::startRead()
    {
        sys::dev::msg::Transciever request(device, sys::dev::msg::Transciever::READ, READ_SIZE, etl::span<uint8_t>(rxBuffer, READ_SIZE));
        request.sender.portId = getId();
        bus.send(request);
    }

    void Terminal::flush()
    {
        if(not opened or writing or pending.empty())
            return;

        auto size = pending.size() < CHUNK_SIZE ? pending.size() : CHUNK_SIZE;
        etl::copy_n(pending.begin(), size, chunk);
        pending.erase(pending.begin(), pending.begin() + size);

        writing = true;
        sys::dev::msg::Transciever request(device, sys::dev::msg::Transciever::WRITE, size, etl::span<uint8_t>(chunk, size));
        request.sender.portId = getId();
        bus.send(request);
    }
}
