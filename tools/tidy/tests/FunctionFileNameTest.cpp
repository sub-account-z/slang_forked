// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("FunctionFileName: violation case 1") {
    auto result = runCheckTest("FunctionFileName", R"(
function automatic logic foo(input logic a);
    foo = a;
endfunction
)", "/tmp/function_filename_violation_case1_bar.sv");
    CHECK_FALSE(result);
}

TEST_CASE("FunctionFileName: violation case 2") {
    auto result = runCheckTest("FunctionFileName", R"(
function automatic logic foo(input logic a);
    foo = a;
endfunction
)", "/tmp/function_filename_violation_case2_foo.txt");
    CHECK_FALSE(result);
}

TEST_CASE("FunctionFileName: pass case 1") {
    auto result = runCheckTest("FunctionFileName", R"(
function automatic logic foo(input logic a);
    foo = a;
endfunction
)", "/tmp/function_filename_pass_case1_foo.sv");
    CHECK(result);
}

TEST_CASE("FunctionFileName: pass case 2") {
    auto result = runCheckTest("FunctionFileName", R"(
function automatic logic foo(input logic a);
    foo = a;
endfunction
)", "/tmp/function_filename_pass_case2_foo.v");
    CHECK(result);
}
