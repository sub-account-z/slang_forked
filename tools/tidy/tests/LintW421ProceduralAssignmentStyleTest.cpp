// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW421ProceduralAssignmentStyle: violation case 1") {
    auto result = runCheckTest("LintW421ProceduralAssignmentStyle", R"(
module top;
logic a, b, y;
always y = a & b;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW421ProceduralAssignmentStyle: pass case 1") {
    auto result = runCheckTest("LintW421ProceduralAssignmentStyle", R"(
module top ;
    logic a;
    logic b;
    logic y;
    always_comb y = a & b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW421ProceduralAssignmentStyle: pass case 2") {
    auto result = runCheckTest("LintW421ProceduralAssignmentStyle", R"(
module top (
    input logic clk
);
    logic d;
    logic q;
    always_ff @(posedge clk) q <= d;
endmodule
)");
    CHECK(result);
}
