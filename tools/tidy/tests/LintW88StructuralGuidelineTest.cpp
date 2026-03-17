// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW88StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW88StructuralGuideline", R"(
module test(in1, in2, out1);
    input [3:0] in1, in2;
    output [3:0] out1;

    reg [3:0] out1;
    reg [7:0] mem [0:3];
 
    always@(in1)
        begin
            out1 = in1 & in2;
            mem[0] = {in1,out1};
            mem[2] = {in1,in2};
        end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW88StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW88StructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW88StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW88StructuralGuideline", R"(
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

TEST_CASE("LintW88StructuralGuideline: pass case 3") {
    auto result = runCheckTest("LintW88StructuralGuideline", R"SV(
module top(input logic clk, input logic [7:0] d0, input logic [7:0] d1);
    logic [7:0] mem [0:1];

    always_ff @(posedge clk)
        mem[0] <= d0;

    always_ff @(posedge clk)
        mem[1] <= d1;
endmodule
)SV");
    CHECK(result);
}

TEST_CASE("LintW88StructuralGuideline: pass case 4") {
    auto result = runCheckTest("LintW88StructuralGuideline", R"SV(
module top(input logic clk, input logic [1:0] idx, input logic [7:0] d);
    logic [7:0] mem [0:3];

    always_ff @(posedge clk)
        mem[idx] <= d;
endmodule
)SV");
    CHECK(result);
}

TEST_CASE("LintW88StructuralGuideline: pass case 5") {
    auto result = runCheckTest("LintW88StructuralGuideline", R"SV(
module top(input logic clk, input logic [7:0] d);
    logic [7:0] mem [0:3];

    always_ff @(posedge clk)
        mem <= '{default: d};
endmodule
)SV");
    CHECK(result);
}
