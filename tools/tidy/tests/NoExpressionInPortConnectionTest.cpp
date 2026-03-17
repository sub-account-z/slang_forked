// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NoExpressionInPortConnection: expressions in named connections are rejected") {
    auto result = runCheckTest("NoExpressionInPortConnection", R"(
module child(input logic a, output logic y);
endmodule

module top;
    logic a, b, y;
    child u0(.a(a & b), .y(y));
endmodule
)" );
    CHECK_FALSE(result);
}

TEST_CASE("NoExpressionInPortConnection: ternaries in named connections are rejected") {
    auto result = runCheckTest("NoExpressionInPortConnection", R"(
module child(input logic a, output logic y);
endmodule

module top;
    logic a, b, sel, y;
    child u0(.a(sel ? a : b), .y(y));
endmodule
)" );
    CHECK_FALSE(result);
}

TEST_CASE("NoExpressionInPortConnection: signal names in named connections are accepted") {
    auto result = runCheckTest("NoExpressionInPortConnection", R"(
module child(input logic a, output logic y);
endmodule

module top;
    logic a_sig, y;
    child u0(.a(a_sig), .y(y));
endmodule
)" );
    CHECK(result);
}