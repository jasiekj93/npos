/**
 * @file Flags.test.cpp
 * @author Adrian Szczepanski
 * @date 13-10-2026
 */

#include <libnpos/sys/fs/Flags.hpp>

#include <CppUTest/TestHarness.h>

TEST_GROUP(Flags)
{
};

TEST(Flags, ReadWriteIsReadAndWrite)
{
    CHECK_EQUAL(npos::sys::fs::Flags::READ_ONLY | npos::sys::fs::Flags::WRITE_ONLY, npos::sys::fs::Flags::READ_WRITE);
}

TEST(Flags, ModifiersDoNotOverlapAccessModes)
{
    auto modifiers = npos::sys::fs::Flags::CREATE | npos::sys::fs::Flags::EXCLUSIVE | npos::sys::fs::Flags::TRUNCATE | npos::sys::fs::Flags::APPEND;

    CHECK_EQUAL(0, modifiers & npos::sys::fs::Flags::READ_WRITE);
}

TEST(Flags, ModifiersAreSeparateBits)
{
    CHECK_EQUAL(0x0F00, npos::sys::fs::Flags::CREATE | npos::sys::fs::Flags::EXCLUSIVE | npos::sys::fs::Flags::TRUNCATE | npos::sys::fs::Flags::APPEND);
}
