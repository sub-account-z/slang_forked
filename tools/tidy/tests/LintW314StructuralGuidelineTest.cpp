// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW314StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW314StructuralGuideline", R"(
module top;
    logic out1;
    logic [3:0] count;
    assign out1 = count + 4'd1;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW314StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW314StructuralGuideline", R"(
module top;
    logic out1;
    logic [7:0] count;
    always_comb out1 = count;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW314StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW314StructuralGuideline", R"(
module top;
    logic out1;
    logic [3:0] count;
    always_comb out1 = count[0];
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW314StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW314StructuralGuideline", R"(
module top;
    logic out1;
    integer count;
    always_comb out1 = count[0];
endmodule
)");
    CHECK(result);
}
