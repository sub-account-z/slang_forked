// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW175UnusedParameter: violation case 1") {
    auto result = runCheckTest("LintW175UnusedParameter", R"(
module top;
    parameter int WIDTH = 8;
    logic y;
endmodule
)" );
    CHECK_FALSE(result);
}

TEST_CASE("LintW175UnusedParameter: violation case 2") {
    auto result = runCheckTest("LintW175UnusedParameter", R"(
module top;
    localparam int DEPTH = 4;
    logic y;
endmodule
)" );
    CHECK_FALSE(result);
}

TEST_CASE("LintW175UnusedParameter: pass case 1") {
    auto result = runCheckTest("LintW175UnusedParameter", R"(
module top;
    parameter int WIDTH = 8;
    logic [WIDTH-1:0] y;
endmodule
)" );
    CHECK(result);
}

TEST_CASE("LintW175UnusedParameter: pass case 2") {
    auto result = runCheckTest("LintW175UnusedParameter", R"(
module top;
    localparam int DEPTH = 4;
    logic [$clog2(DEPTH)-1:0] idx;
endmodule
)" );
    CHECK(result);
}
