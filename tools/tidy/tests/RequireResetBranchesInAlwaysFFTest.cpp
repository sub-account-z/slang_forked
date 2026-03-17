// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("RequireResetBranchesInAlwaysFF: violation case 1") {
    auto result = runCheckTest("RequireResetBranchesInAlwaysFF", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic d;
    logic q;
    always_ff @(posedge clk or negedge rst_n) q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("RequireResetBranchesInAlwaysFF: violation case 2") {
    auto result = runCheckTest("RequireResetBranchesInAlwaysFF", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic q;
    always_ff @(posedge clk or negedge rst_n) if (!rst_n) q <= '0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("RequireResetBranchesInAlwaysFF: violation case 3") {
    auto result = runCheckTest("RequireResetBranchesInAlwaysFF", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic d;
    logic q;
    always_ff @(posedge clk) if (!rst_n) q <= d;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("RequireResetBranchesInAlwaysFF: pass case 1") {
    auto result = runCheckTest("RequireResetBranchesInAlwaysFF", R"(
module top (
    input logic clk,
    input logic rst_n
);
    logic d;
    logic q;
    always_ff @(posedge clk or negedge rst_n) if (!rst_n) q <= '0; else q <= d;
endmodule
)");
    CHECK(result);
}

TEST_CASE("RequireResetBranchesInAlwaysFF: pass case 2") {
    auto result = runCheckTest("RequireResetBranchesInAlwaysFF", R"(
module top (
    input logic clk
);
    logic d;
    logic q;
    always_ff @(posedge clk) q <= d; // allowed when no reset policy is not required
endmodule
)");
    CHECK(result);
}
