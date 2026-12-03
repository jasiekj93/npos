#pragma once

/**
 * @file Terminal.hpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <etl/optional.h>
#include <etl/pool.h>
#include <etl/queue.h>
#include <etl/span.h>
#include <etl/string.h>
#include <etl/string_view.h>
#include <etl/utility.h>
#include <etl/vector.h>

#include <libnpos/kernel/nps/Task.hpp>
#include <libnpos/kernel/ipc/Bus.hpp>
#include <libnpos/kernel/ipc/Port.hpp>
#include <libnpos/sys/dev/msg/Open.hpp>
#include <libnpos/sys/dev/msg/Transciever.hpp>
#include <libnpos/sys/log/Api.hpp>
#include <libnpos/sys/log/LogStream.hpp>
#include <libnpos/sys/log/msg/Syslog.hpp>
#include <libnpos/sys/log/msg/RegisterName.hpp>
#include <libnpos/console/Program.hpp>
#include <libnpos/console/utils/Text.hpp>

namespace npos::console::task
{
    // Line terminal over a sys::dev::msg::Transciever device (e.g. uart). Runs registered programs.
    // It is a task of its own and the Api of its programs, so it gets every answer addressed to it.
    class Terminal : public kernel::nps::Task, public kernel::ipc::Port, public kernel::ipc::Service::Api, public Program::Host
    {
    public:
        static constexpr size_t LINE_SIZE = 128;
        static constexpr size_t READ_SIZE = 64;
        static constexpr size_t OUTPUT_SIZE = 1024;
        static constexpr size_t CHUNK_SIZE = 64;
        static constexpr size_t MAX_READ_ERRORS = 3;
        static constexpr size_t HISTORY_SIZE = 5;
        static constexpr size_t GREETING_SIZE = 96;

        using MessageQueueInt = etl::iqueue<kernel::ipc::Message*>;
        using PayloadPoolInt = etl::ipool;
        using ProgramListInt = etl::ivector<Program*>;
        using RegisteredNamesInt = etl::ivector<etl::pair<kernel::ipc::Oid, etl::string_view>>;

        template<size_t N>
        using RegisteredNames = etl::vector<etl::pair<kernel::ipc::Oid, etl::string_view>, N>;

        template<size_t N>
        using MessageQueue = etl::queue<kernel::ipc::Message*, N>;

        template<size_t N>
        using ProgramList = etl::vector<Program*, N>;

        template<size_t N>
        using PayloadPool = etl::generic_pool<sys::log::LogStream::MAX_MESSAGE_LENGTH, 1, N>;

        // Slots of the payload pool hold the text of one log each.
        Terminal(Priority priority, MessageQueueInt& requestQueue, MessageQueueInt& responseQueue, PayloadPoolInt& payloads, ProgramListInt& programs,
            RegisteredNamesInt& names, kernel::ipc::Bus& bus, etl::string_view deviceName);

        bool addProgram(Program& program);

        inline void setLogLevel(sys::log::Level level) { logLevel = level; }
        inline void setCustomPrompt(etl::string_view prompt) { customPrompt = prompt; }
        inline void setCustomGreetings(etl::string_view greetings) { customGreetings = greetings; }

        //Port
        bool accepts(kernel::ipc::Message::Type type) const override;
        // The log text lives in the sender's buffer, so it is moved to a slot of the payload pool before queueing.
        void receiveRequest(const kernel::ipc::Message& message) override;
        // Only answers to our own requests matter.
        void receiveResponse(const kernel::ipc::Message& message) override;
        void handleUnknownRequest(kernel::ipc::Message& message) override;

        //nps::Task
        void initialize() override;
        bool isReady() const override;
        void process() override;

        //Service::Api
        void send(kernel::ipc::Service& sender, kernel::ipc::Message& message) override;
        void respond(kernel::ipc::Message& message) override;
        inline kernel::ipc::PortId getPortId() const override { return getId(); }

        // Program::Host
        size_t print(etl::string_view output) override;
        void exit(Program& program, int code) override;
        etl::string_view getWorkingDirectory() const override;
        bool setWorkingDirectory(etl::string_view path) override;

    private:
        enum class Escape { NONE, ESC, CSI, SS3 };

        bool storeLog(kernel::ipc::Message& message);
        void handleRequest(kernel::ipc::Message& message);
        void handleResponse(kernel::ipc::Message& message);
        void onOpenResponse(sys::dev::msg::Open& response);
        void onTranscieverResponse(sys::dev::msg::Transciever& response);
        // The name must stay valid for the lifetime of the program (e.g. a string literal).
        void onRegisterNameRequest(sys::log::msg::RegisterName& request);
        // Prints the log above the edited line, then restores the line.
        void onLogRequest(kernel::ipc::Message& message);

        void printGreeting();
        void printSender(kernel::ipc::Oid oid);

        // Every received byte is a key press.
        void onByte(uint8_t c);
        void onSequence(uint8_t final, size_t number);

        void insert(char c);
        void backspace();
        // Deletes the character under the cursor.
        void erase();
        void moveTo(size_t position);
        void move(size_t count, char direction);
        void redraw();
        void replaceLine(etl::string_view text);

        void historyPrevious();
        void historyNext();
        void remember();

        void enter();
        void execute();
        void help();
        void prompt();
        void printPrompt();

        void startRead();
        void flush();

        MessageQueueInt& requestQueue;
        MessageQueueInt& responseQueue;
        PayloadPoolInt& payloads;
        ProgramListInt& programs;
        RegisteredNamesInt& names;
        kernel::ipc::Bus& bus;
        etl::string_view deviceName;
        kernel::ipc::Oid device = kernel::ipc::NULL_OID;
        sys::log::Level logLevel;

        bool opened = false;
        bool writing = false;
        size_t readErrors = 0;
        Program* running = nullptr;

        etl::string<utils::text::MAX_PATH> cwd = "/";
        etl::string<LINE_SIZE> line;
        size_t cursor = 0;
        bool promptShown = false;

        etl::string<LINE_SIZE> history[HISTORY_SIZE];
        size_t historyCount = 0;
        int historyIndex = -1;
        etl::string<LINE_SIZE> draft;

        Escape escape = Escape::NONE;
        size_t param = 0;
        bool afterSeparator = false;

        etl::vector<uint8_t, OUTPUT_SIZE> pending;
        uint8_t chunk[CHUNK_SIZE];
        uint8_t rxBuffer[READ_SIZE];
        uint8_t lastInput = 0;
        char lastOutput = 0;
        etl::optional<etl::string_view> customGreetings = etl::nullopt;
        etl::optional<etl::string_view> customPrompt = etl::nullopt;
    };


    template <size_t REQUEST_SIZE, size_t RESPONSE_SIZE, size_t PROGRAMS, size_t PAYLOADS, size_t NAMES = 16>
    class TerminalStatic : public Terminal
    {
    public:
        TerminalStatic(Priority priority, kernel::ipc::Bus& bus, etl::string_view deviceName)
            : Terminal(priority, requestQueueStatic, responseQueueStatic, 
                        payloadsStatic, programsStatic, namesStatic, bus, deviceName)
        {
        }

    private:
        MessageQueue<REQUEST_SIZE> requestQueueStatic;
        MessageQueue<RESPONSE_SIZE> responseQueueStatic;
        PayloadPool<PAYLOADS> payloadsStatic;
        ProgramList<PROGRAMS> programsStatic;
        RegisteredNames<NAMES> namesStatic;
    };
}
