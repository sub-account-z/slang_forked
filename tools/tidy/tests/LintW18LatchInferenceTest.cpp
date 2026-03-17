// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW18LatchInference: violation case 1") {
    auto result = runCheckTest("LintW18LatchInference", R"(
module top ;
    logic d;
    logic en;
    logic q;
    always_comb if (en) q = d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW18LatchInference: violation case 2") {
    auto result = runCheckTest("LintW18LatchInference", R"(
module top ;
    logic en;
    logic d;
    logic q;
    always_latch if (en) q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW18LatchInference: violation case 3") {
    auto result = runCheckTest("LintW18LatchInference", R"(
module top ;
    logic a;
    logic sel;
    logic y;
    always_comb case (sel) 1'b1: y = a; endcase
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW18LatchInference: pass case 1") {
    auto result = runCheckTest("LintW18LatchInference", R"(
module top ;
    logic d;
    logic en;
    logic q;
    always_comb begin q = 1'b0; if (en) q = d; end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW18LatchInference: pass case 2") {
    auto result = runCheckTest("LintW18LatchInference", R"(
module top ;
    logic clk;
    logic d;
    logic q;
    always_ff @(posedge clk) q <= d;
endmodule
)");
    CHECK(result);
}
