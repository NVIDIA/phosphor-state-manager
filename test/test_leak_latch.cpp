// SPDX-License-Identifier: Apache-2.0
// SPDX-FileCopyrightText: Copyright (c) 2026 NVIDIA CORPORATION &
// AFFILIATES. All rights reserved.

#include "utils.hpp"

#include <unistd.h>

#include <filesystem>
#include <fstream>

#include <gtest/gtest.h>

namespace fs = std::filesystem;
using phosphor::state::manager::utils::isLeakCritical;

class LeakLatchTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        dir = fs::temp_directory_path() /
              ("leak-latch-test-" + std::to_string(::getpid()));
        fs::remove_all(dir);
    }

    void TearDown() override
    {
        fs::remove_all(dir);
    }

    fs::path dir;
};

TEST_F(LeakLatchTest, MissingDirectoryIsNotCritical)
{
    EXPECT_FALSE(isLeakCritical(dir.c_str()));
}

TEST_F(LeakLatchTest, EmptyDirectoryIsNotCritical)
{
    fs::create_directories(dir);
    EXPECT_FALSE(isLeakCritical(dir.c_str()));
}

TEST_F(LeakLatchTest, LatchedDetectorIsCritical)
{
    fs::create_directories(dir);
    std::ofstream latch(dir / "leakage1");
    latch << "leakage1\n";
    latch.close();
    ASSERT_TRUE(latch.good()) << "failed to write latch file";
    EXPECT_TRUE(isLeakCritical(dir.c_str()));
}

TEST_F(LeakLatchTest, ClearedLatchIsNotCritical)
{
    fs::create_directories(dir);
    std::ofstream latch(dir / "leakage1");
    latch << "leakage1\n";
    latch.close();
    ASSERT_TRUE(latch.good()) << "failed to write latch file";
    ASSERT_TRUE(isLeakCritical(dir.c_str()));
    fs::remove(dir / "leakage1");
    EXPECT_FALSE(isLeakCritical(dir.c_str()));
}

TEST_F(LeakLatchTest, UnreadableLatchDirIsCritical)
{
    // A path that exists but is not a directory fails with ENOTDIR, which
    // leaves the leak state unknown and must not permit power on.
    std::ofstream notADir(dir);
    notADir << "x";
    notADir.close();
    ASSERT_TRUE(notADir.good()) << "failed to create blocking file";
    EXPECT_TRUE(isLeakCritical(dir.c_str()));
}
