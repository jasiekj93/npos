/**
 * @file Sha256sum.cpp
 * @author Adrian Szczepanski
 * @date 19-11-2026
 */

#include "Sha256sum.hpp"

#include <libnpos/mdlwr/console/utils/Text.hpp>
#include <libnpos/mdlwr/dev/Api.hpp>

namespace npos::mdlwr::console::program
{
    Sha256sum::Sha256sum(Api& api)
        : utils::Command(api, "sha256sum", "sha256sum <file>... - print SHA-256 digests of files",
            "usage: sha256sum <file>...\r\n", "", 1)
    {
    }

    void Sha256sum::resume()
    {
        if(state == State::PRINTING)
            print();
    }

    void Sha256sum::handleResponse(npos::kernel::ipc::Message& message)
    {
        if(state != State::HASHING or message.type != mdlwr::dev::msg::Type::FILE_HASH)
            return;

        auto status = static_cast<mdlwr::dev::msg::FileHash&>(message).getStatus();

        if(status != mdlwr::dev::msg::FileHash::SUCCESS)
        {
            error("cannot read", operand, {}, utils::text::describe(status));
            return next();
        }

        line.clear();

        for(auto byte : digest)
            npos::console::utils::text::appendHex(line, byte);

        line.append("  ");
        line.append(operand.data(), operand.size());
        line.append("\r\n");
        offset = 0;
        state = State::PRINTING;
        print();
    }

    void Sha256sum::begin()
    {
        operandsLeft = operands;
        next();
    }

    void Sha256sum::next()
    {
        while(operandsLeft > 0)
        {
            operandsLeft--;
            operand = nextOperand();

            if(resolve(operand, path))
            {
                state = State::HASHING;
                return mdlwr::dev::api::fileHash(*this, etl::string_view(path.c_str(), path.size()),
                    etl::span<uint8_t>(digest, sizeof(digest)));
            }

            error("cannot read", operand, {}, "name too long");
        }

        state = State::IDLE;
        finish();
    }

    void Sha256sum::print()
    {
        offset += host->print(etl::string_view(line.c_str() + offset, line.size() - offset));

        if(offset >= line.size())
            next();
    }
}
