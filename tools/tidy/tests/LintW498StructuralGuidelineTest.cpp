// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW498StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW498StructuralGuideline", R"(
module top;
  logic [7:0] bus;
  logic [3:0] partial;
  assign bus = 8'hAA;
  assign partial = bus[3:0];  // not all bits of bus read
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW498StructuralGuideline: violation case 2") {
  auto result = runCheckTest("LintW498StructuralGuideline", R"(
module top(input logic sel);
  logic [7:0] bus;
  logic out;
  assign bus = 8'hAA;
  assign out = sel ? bus[3] : bus[4];
endmodule
)");
  CHECK_FALSE(result);
}

TEST_CASE("LintW498StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW498StructuralGuideline", R"(
module top;
  logic [7:0] bus;
  logic [7:0] out;
  assign bus = 8'hAA;
  assign out = bus;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW498StructuralGuideline: pass case 2") {
  auto result = runCheckTest("LintW498StructuralGuideline", R"(
module top;
  logic [7:0] bus;
  logic [3:0] lo;
  logic [3:0] hi;
  assign bus = 8'hAA;
  assign lo = bus[3:0];
  assign hi = bus[7:4];
endmodule
)");
  CHECK(result);
}
