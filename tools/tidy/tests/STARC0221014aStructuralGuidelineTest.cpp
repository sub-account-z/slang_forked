// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC0221014aStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC0221014aStructuralGuideline", R"(
module top;
  logic [7:0] data;
  logic y;
  assign y = (data == 8'bxxxx_xxxx);  // compared with X
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC0221014aStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC0221014aStructuralGuideline", R"(
module top;
  logic [7:0] data;
  logic y;
  assign y = (data == 8'hFF);
endmodule
)");
    CHECK(result);
}
