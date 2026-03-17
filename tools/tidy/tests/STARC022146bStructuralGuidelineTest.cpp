// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022146bStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022146bStructuralGuideline", R"(
module top;
  logic [127:0] wide;
  logic y;
  assign y = |wide;  // reduction of large expression
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022146bStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022146bStructuralGuideline", R"(
module top;
  logic [7:0] a;
  logic y;
  assign y = |a;
endmodule
)");
    CHECK(result);
}
