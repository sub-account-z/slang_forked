// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("OutputRegPortStyle: violation case 1") {
  auto result = runCheckTest("OutputRegPortStyle", R"(
module top(input logic a, output reg y);
  always_comb y = a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("OutputRegPortStyle: pass case 1") {
  auto result = runCheckTest("OutputRegPortStyle", R"(
module top(input logic a, output logic y);
  assign y = a;
endmodule
)");
    CHECK(result);
}
