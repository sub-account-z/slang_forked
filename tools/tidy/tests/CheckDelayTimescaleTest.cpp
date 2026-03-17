// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("CheckDelayTimescale: violation case 1") {
    auto result = runCheckTest("CheckDelayTimescale", R"(
module top;
  logic a, y;
  assign #10 y = a;  // delay without timescale
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("CheckDelayTimescale: pass case 1") {
    auto result = runCheckTest("CheckDelayTimescale", R"(
`timescale 1ns/1ps
module top;
    logic a, y;
    assign #10 y = a;
endmodule
)");
    CHECK(result);
}
