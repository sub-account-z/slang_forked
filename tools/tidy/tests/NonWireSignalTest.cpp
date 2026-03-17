// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NonWireSignal: violation case 1") {
    auto result = runCheckTest("NonWireSignal", R"(
module top(input logic a, input logic b, output wand y);
    assign y = a;
    assign y = b;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NonWireSignal: violation case 2") {
    auto result = runCheckTest("NonWireSignal", R"(
module top;
    wor y;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NonWireSignal: pass case 1") {
    auto result = runCheckTest("NonWireSignal", R"(
module top(input logic a, input logic b, output logic y);
    logic tmp;
    assign tmp = a & b;
    assign y = tmp;
endmodule
)");
    CHECK(result);
}

TEST_CASE("NonWireSignal: pass case 2") {
    auto result = runCheckTest("NonWireSignal", R"(
module top(input logic a, input logic b, output wire y);
    assign y = a & b;
endmodule
)");
    CHECK(result);
}
