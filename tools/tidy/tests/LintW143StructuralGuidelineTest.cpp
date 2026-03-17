// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW143StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW143StructuralGuideline", R"(
`define FOO 1
`define FOO 2
module top;
    logic [(`FOO)-1:0] data;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW143StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW143StructuralGuideline", R"(
`define BAR 1
module top;
    logic [(`BAR)-1:0] data;
endmodule
)");
    CHECK(result);
}
