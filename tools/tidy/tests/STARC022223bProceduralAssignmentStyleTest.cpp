// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022223bProceduralAssignmentStyle: violation case 1") {
    auto result = runCheckTest("STARC022223bProceduralAssignmentStyle", R"(
module top;
  logic x;
  always begin x = 1'b1; end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022223bProceduralAssignmentStyle: pass case 1") {
    auto result = runCheckTest("STARC022223bProceduralAssignmentStyle", R"(
module top ;
    logic a;
    logic b;
    logic y;
    always_comb y = a & b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC022223bProceduralAssignmentStyle: pass case 2") {
    auto result = runCheckTest("STARC022223bProceduralAssignmentStyle", R"(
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
