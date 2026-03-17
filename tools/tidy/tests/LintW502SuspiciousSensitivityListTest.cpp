// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW502SuspiciousSensitivityList: violation case 1") {
    auto result = runCheckTest("LintW502SuspiciousSensitivityList", R"(
module dut(out1, a);
output out1;
input a;
reg out1;
always @(a or out1) out1 = a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW502SuspiciousSensitivityList: violation case 2") {
    auto result = runCheckTest("LintW502SuspiciousSensitivityList", R"(
module test(out1,inp1);
output out1;
input inp1;
reg out1;

always@(inp1 or out1)
  begin
out1 <= inp1;  
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW502SuspiciousSensitivityList: pass case 1") {
    auto result = runCheckTest("LintW502SuspiciousSensitivityList", R"(
module top ;
    logic a;
    logic b;
    logic y;
    always_comb y = a & b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW502SuspiciousSensitivityList: pass case 2") {
    auto result = runCheckTest("LintW502SuspiciousSensitivityList", R"(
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
