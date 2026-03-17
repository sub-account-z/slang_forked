// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW425StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW425StructuralGuideline", R"(
module test (clk1, in1, in2, cntr, out1);
  input clk1, in1, in2;
  input [1:0] cntr;
  output out1;

  assign out1 = func1(cntr, in2, clk1);

  function func1;
    input clk, in_f;
    input [1:0] cntr_f;

    if (clk == 1'b0)
      func1 = in1 + cntr_f[1];
    else
      func1 = cntr_f[0];
  endfunction
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW425StructuralGuideline: violation case 2") {
        auto result = runCheckTest("LintW425StructuralGuideline", R"(
module top(input logic clk_i, input logic d_i, output logic y_o);
    logic global_state;

    function automatic logic use_global(input logic in);
        begin
            use_global = in ^ global_state;
        end
    endfunction

    always_comb y_o = use_global(d_i);
endmodule
)");
        CHECK_FALSE(result);
}

TEST_CASE("LintW425StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW425StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW425StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW425StructuralGuideline", R"(
module child(input logic a, input logic b, input logic sel,
             input logic clk_i, input logic rst_ni, input logic addr,
             output logic y, output logic q_o);
    assign y = a;
    assign q_o = a;
endmodule

module top ;
    logic a;
    logic y;
    child u0(.a(a), .y(y));
endmodule
)");
    CHECK(result);
}
