// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW551CaseAndControlFlowSafety: violation case 1") {
    auto result = runCheckTest("LintW551CaseAndControlFlowSafety", R"(
module test(inp, outp, sel);
  input [3:0] inp;
  input [1:0] sel;
  output outp;
  reg outp;

  always @(sel or inp)
    case(sel)//synopsys full_case
      2'bx0 : outp = inp[0];
      2'b01 : outp = inp[1];
      2'b10 : outp = inp[2];
      default: outp = inp[3];
    endcase

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW551CaseAndControlFlowSafety: violation case 2") {
    auto result = runCheckTest("LintW551CaseAndControlFlowSafety", R"(
module test;
wire a, b, c;
logic x;
always @ (a, b, c)
begin
  priority casez (c)
  a: x = 1'b0;
  b: x = 1'b1;
default: x = x;  
endcase
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW551CaseAndControlFlowSafety: violation case 3") {
    auto result = runCheckTest("LintW551CaseAndControlFlowSafety", R"(
module top ;
    logic a;
    logic b;
    logic sel;
    logic y;
    always_comb begin
        unique case (sel)
            1'b0: y = a;
            1'b1: y = b;
            default: y = '0;
        endcase
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW551CaseAndControlFlowSafety: pass case 1") {
    auto result = runCheckTest("LintW551CaseAndControlFlowSafety", R"(
module top ;
    logic a;
    logic b;
    logic sel;
    logic y;
    always_comb begin
        case (sel)
            1'b0: y = a;
            1'b1: y = b;
            default: y = '0;
        endcase
    end
endmodule
)" );
    CHECK(result);
}

TEST_CASE("LintW551CaseAndControlFlowSafety: pass case 2") {
    auto result = runCheckTest("LintW551CaseAndControlFlowSafety", R"(
module top ;
    logic [1:0] sel;
    logic y;
    always_comb begin
        unique case (sel)
            2'b00: y = 1'b0;
            2'b01: y = 1'b1;
            2'b10: y = 1'b0;
            2'b11: y = 1'b1;
        endcase
    end
endmodule
)");
    CHECK(result);
}
