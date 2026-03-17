// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NoVerilogPrims: violation case 1") {
    auto result = runCheckTest("NoVerilogPrims", R"(
module top;
  logic a, b, y;
  and g1(y, a, b);  // Verilog primitive
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NoVerilogPrims: pass case 1") {
    auto result = runCheckTest("NoVerilogPrims", R"(
module top;
  logic a, b, y;
  assign y = a & b;
endmodule
)");
    CHECK(result);
}
