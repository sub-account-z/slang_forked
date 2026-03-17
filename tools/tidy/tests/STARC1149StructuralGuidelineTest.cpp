// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC1149StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC1149StructuralGuideline", R"(
module top;
  parameter P = 64'hFFFF_FFFF_FFFF_FFFF;  // >32 bits, no width
  logic [63:0] data;
  assign data = P;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC1149StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC1149StructuralGuideline", R"(
module top;
  parameter logic [63:0] P = 64'hFFFF_FFFF_FFFF_FFFF;
  logic [63:0] data;
  assign data = P;
endmodule
)");
    CHECK(result);
}
