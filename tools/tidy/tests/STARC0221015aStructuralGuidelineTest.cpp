// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC0221015aStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC0221015aStructuralGuideline", R"(
module top;
  logic [7:0] data;
  assign data = 8'bxxxx_xxxx;  // X value used
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC0221015aStructuralGuideline: violation case 2") {
    auto result = runCheckTest("STARC0221015aStructuralGuideline", R"(
module top;
  logic sel;
  logic data;
  assign data = sel ? 1'bx : 1'b0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC0221015aStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC0221015aStructuralGuideline", R"(
module top;
  logic hazard_stall;
  logic data;
  assign data = hazard_stall ? 1'b1 : 1'b0;
endmodule
)");
    CHECK(result);
}
