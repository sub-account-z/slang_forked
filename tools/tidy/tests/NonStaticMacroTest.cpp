// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NonStaticMacro: violation case 1") {
    auto result = runCheckTest("NonStaticMacro", R"(
module top;
  logic sig;
  `define VAL sig  // macro evaluates to non-static value
  logic y;
  assign y = `VAL;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NonStaticMacro: pass case 1") {
    auto result = runCheckTest("NonStaticMacro", R"(
module top;
    `define CONST_VAL 8
    logic [`CONST_VAL-1:0] data;
endmodule
)");
        CHECK(result);
}

TEST_CASE("NonStaticMacro: pass case 2") {
        auto result = runCheckTest("NonStaticMacro", R"(
module top;
    logic a;
    logic y;
    assign y = a;
endmodule
)");
    CHECK(result);
}
