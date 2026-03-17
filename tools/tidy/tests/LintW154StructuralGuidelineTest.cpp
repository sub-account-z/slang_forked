// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW154StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW154StructuralGuideline", R"(
module top(output logic y);
  assign y = implicit_net;  // implicit net declaration
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW154StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW154StructuralGuideline", R"(
module top(output logic y);
  logic a;
  assign y = a;
endmodule
)");
    CHECK(result);
}
