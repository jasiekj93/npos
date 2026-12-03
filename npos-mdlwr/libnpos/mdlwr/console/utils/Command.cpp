/**
 * @file Command.cpp
 * @author Adrian Szczepanski
 * @date 18-11-2026
 */

#include "Command.hpp"

#include <libnpos/sys/fs/Api.hpp>

namespace npos::mdlwr::console::utils
{
    void Command::start(Host& terminal, etl::string_view arguments)
    {
        host = &terminal;
        exitCode = 0;
        recursive = force = false;

        if(arguments.size() > ARGUMENTS_SIZE)
        {
            exitCode = 1;
            host->print(getName());
            host->print(": arguments too long\r\n");
            return finish();
        }

        text.assign(arguments.data(), arguments.size());
        rest = etl::string_view(text.c_str(), text.size());

        if(not parseOptions())
            return finish();

        countOperands();

        if(operands < minOperands)
        {
            exitCode = 1;
            host->print(usage);
            return finish();
        }

        begin();
    }

    Command::Command(Api& api, etl::string_view name, etl::string_view description, etl::string_view usage,
        etl::string_view options, size_t minOperands)
        : Program(api, name, description)
        , usage(usage)
        , options(options)
        , minOperands(minOperands)
    {
    }

    void Command::finish()
    {
        host->exit(*this, exitCode);
    }

    etl::string_view Command::nextOperand()
    {
        return npos::console::utils::text::token(rest);
    }

    bool Command::resolve(etl::string_view operand, Path& path)
    {
        return npos::console::utils::text::resolve(host->getWorkingDirectory(), operand, path);
    }

    void Command::stat(const Path& path)
    {
        npos::sys::fs::api::stat(*this, etl::string_view(path.c_str(), path.size()), info);
    }

    void Command::error(const char* action, etl::string_view first, etl::string_view second, const char* reason)
    {
        exitCode = 1;
        host->print(getName());
        host->print(": ");
        host->print(action);
        host->print(" '");
        host->print(first);
        host->print("'");

        if(not second.empty())
        {
            host->print(" to '");
            host->print(second);
            host->print("'");
        }

        host->print(": ");
        host->print(reason);
        host->print("\r\n");
    }

    bool Command::parseOptions()
    {
        while(true)
        {
            auto next = rest;
            auto word = npos::console::utils::text::token(next);

            if(word.size() < 2 or word.front() != '-')
                return true;

            rest = next;

            if(word == etl::string_view("--"))
                return true;

            for(auto letter : word.substr(1))
            {
                if(not setOption(letter))
                {
                    exitCode = 1;
                    host->print(getName());
                    host->print(": invalid option -- '");
                    host->print(etl::string_view(&letter, 1));
                    host->print("'\r\n");
                    host->print(usage);
                    return false;
                }
            }
        }
    }

    bool Command::setOption(char letter)
    {
        if((letter == 'r' or letter == 'R') and options.find('r') != etl::string_view::npos)
            recursive = true;
        else if(letter == 'f' and options.find('f') != etl::string_view::npos)
            force = true;
        else
            return false;

        return true;
    }

    void Command::countOperands()
    {
        auto probe = rest;
        operands = 0;

        for(auto word = npos::console::utils::text::token(probe); not word.empty();
            word = npos::console::utils::text::token(probe))
        {
            operands++;
            lastOperand = word;
        }
    }
}
