// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW123StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW123StructuralGuideline", R"(
module test;
  logic a;
  logic y;

  assign y = a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW123StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW123StructuralGuideline", R"(
module top;
    logic [3:0] y;
    logic [3:0] never_set;
    assign y = never_set[2:0];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW123StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW123StructuralGuideline", R"(
module m(input logic a, output logic y); assign y = a; endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW123StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW123StructuralGuideline", R"(
module top;
    logic a;
    logic y;

    assign a = 1'b1;
    assign y = a;
endmodule
)");
    CHECK(result);
}
