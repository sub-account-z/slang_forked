// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW34StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW34StructuralGuideline", R"(
`define UNUSED_MACRO 1
module top;
    logic a;
    assign a = 1'b0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW34StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW34StructuralGuideline", R"(
module top;
    logic [7:0] data;
endmodule
)");
    CHECK(result);
}
