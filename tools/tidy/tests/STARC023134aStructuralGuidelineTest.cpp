// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC023134aStructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC023134aStructuralGuideline", R"(
module top(input logic a, b, output logic y, z);
  // multiple ports on one line
  assign y = a;
  assign z = b;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC023134aStructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC023134aStructuralGuideline", R"(
module top(
  input logic a,
  input logic b,
  output logic y,
  output logic z
);
  assign y = a;
  assign z = b;
endmodule
)");
    CHECK(result);
}
