// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC0221014bStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC0221014bStructuralGuideline", R"(
module top;
  logic [7:0] data;
  logic y;
  assign y = (data == 8'b1010_xxxx);  // value containing X
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC0221014bStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC0221014bStructuralGuideline", R"(
module top;
  logic [7:0] data;
  logic y;
  assign y = (data == 8'hAA);
endmodule
)");
    CHECK(result);
}
