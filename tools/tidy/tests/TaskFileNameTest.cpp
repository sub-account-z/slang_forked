// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("TaskFileName: violation case 1") {
    auto result = runCheckTest("TaskFileName", R"(
task automatic bar(input logic a, output logic y);
    y = a;
endtask
)", "/tmp/task_filename_violation_case1_foo.sv");
    CHECK_FALSE(result);
}

TEST_CASE("TaskFileName: pass case 1") {
    auto result = runCheckTest("TaskFileName", R"(
task automatic bar(input logic a, output logic y);
    y = a;
endtask
)", "/tmp/task_filename_pass_case1_bar.sv");
    CHECK(result);
}

TEST_CASE("TaskFileName: pass case 2") {
    auto result = runCheckTest("TaskFileName", R"(
task automatic bar(input logic a, output logic y);
    y = a;
endtask
)", "/tmp/task_filename_pass_case2_bar.v");
    CHECK(result);
}
