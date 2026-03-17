// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW495StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW495StructuralGuideline", R"(
module top(inout wire io, output wire y);
  assign y = io;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW495StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW495StructuralGuideline", R"(
module top(inout wire io_a, inout wire io_b, input wire a);
  assign io_a = a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW495StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW495StructuralGuideline", R"(
module top(inout wire io, input wire a);
  assign io = a;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW495StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW495StructuralGuideline", R"(
module top(inout tri io, input wire en, input wire a);
  assign io = en ? a : 1'bz;
endmodule
)");
    CHECK(result);
}
