#pragma once

/**
 * @file Command.hpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include <etl/string.h>
#include <etl/string_view.h>

#include <libnpos/console/Program.hpp>
#include <libnpos/console/utils/Text.hpp>
#include <libnpos/sys/fs/Info.hpp>

namespace npos::mdlwr::console::utils
{
    // Base of the programs which work like their linux namesakes: `name [-options] operand...`.
    // It parses the options and counts the operands, a derived program takes it from there in begin().
    // Operands are views into a copy of the arguments, so they stay valid until the next start().
    //
    // The programs send their requests without a recipient, so the services of the middleware are found
    // by the type of the request. They have to run in another task than the terminal.
    class Command : public npos::console::Program
    {
    public:
        static constexpr size_t ARGUMENTS_SIZE = 128;

        using Path = etl::string<npos::console::utils::text::MAX_PATH>;

        void start(Host& terminal, etl::string_view arguments) override;

    protected:
        // `options` lists the accepted ones: 'r' stands for -r and -R, 'f' for -f.
        Command(Api& api, etl::string_view name, etl::string_view description, etl::string_view usage,
            etl::string_view options, size_t minOperands);

        // The options are parsed and there are at least as many operands as the program needs.
        virtual void begin() = 0;

        void finish();

        // Cuts the next operand off the arguments, empty when there are no more.
        etl::string_view nextOperand();

        bool resolve(etl::string_view operand, Path& path);

        void stat(const Path& path);

        // Prints `name: action 'first'[ to 'second']: reason` and remembers that the program failed.
        void error(const char* action, etl::string_view first, etl::string_view second, const char* reason);

        Host* host = nullptr;
        int exitCode = 0;
        bool recursive = false;
        bool force = false;
        size_t operands = 0;
        etl::string_view lastOperand;
        npos::sys::fs::Info info;

    private:
        // Leading words starting with '-' are options, "--" ends them.
        bool parseOptions();

        bool setOption(char letter);

        void countOperands();

        etl::string_view usage;
        etl::string_view options;
        size_t minOperands;
        etl::string<ARGUMENTS_SIZE> text;
        etl::string_view rest;
    };
}
