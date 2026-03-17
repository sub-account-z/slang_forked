// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW164bStructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW164bStructuralGuideline", R"(
module top ;
    logic [3:0] y;
    logic [1:0] a;
    assign y = a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW164bStructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW164bStructuralGuideline", R"(
module top ;
    logic [2:0] y;
    logic [2:0] a;
    assign y = a + 1'b1;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW164bStructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW164bStructuralGuideline", R"(
module top ;
    logic [1:0] y;
    logic [2:0] a;
    assign y = a + 1'b1;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW164bStructuralGuideline: pass case 3") {
    auto result = runCheckTest("LintW164bStructuralGuideline", R"(
module top ;
    logic [1:0] y;
    assign y = 2'b00;
endmodule
)");
    CHECK(result);
}
