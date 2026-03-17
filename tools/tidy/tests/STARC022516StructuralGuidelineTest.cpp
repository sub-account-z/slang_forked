// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022516StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022516StructuralGuideline", R"(
module top(inout logic bus, input logic a, output logic y);
  assign y = bus;  // inout directly connected to output
  assign bus = a;  // inout directly connected to input
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022516StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022516StructuralGuideline", R"(
module top(inout logic bus, input logic en, input logic d);
  assign bus = en ? d : 1'bz;
endmodule
)");
    CHECK(result);
}
