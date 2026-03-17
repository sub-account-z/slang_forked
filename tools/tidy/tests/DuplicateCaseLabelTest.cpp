// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("DuplicateCaseLabel: violation case 1") {
    auto result = runCheckTest("DuplicateCaseLabel", R"(
module cases(a, b, c, o1);
input [3:0]c;
input [3:0]a;
input [1:0]b;

output [3:0]o1;
reg [3:0]o1;

always@(c or b)
  begin
    case(b)   // synopsys parallel_case
      2'b00 : o1 = a || c;
      2'b01 : o1 = a & c;
      2'b00 : o1 = a | c;   
  2'b11 : o1 = a ^ c;
     default : o1 = 0;
    endcase
  end

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("DuplicateCaseLabel: violation case 2") {
    auto result = runCheckTest("DuplicateCaseLabel", R"(
module top;
    logic [2:0] p;
    logic [1:0] out;
    always @(*) begin
        case(p)
            3'b101, 3'b101: out = 2'd2;
            3'b111: out = 2'd1;
            3'b110: out = 2'd3;
            default: out = 2'd0;
        endcase
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("DuplicateCaseLabel: pass case 1") {
    auto result = runCheckTest("DuplicateCaseLabel", R"(
module top ;
    logic a;
    logic b;
    logic sel;
    logic y;
    unique case (sel) 2'b00: y = a; 2'b01: y = b; default: y = '0; endcase
endmodule
)");
    CHECK(result);
}

TEST_CASE("DuplicateCaseLabel: pass case 2") {
    auto result = runCheckTest("DuplicateCaseLabel", R"(
module top ;
    logic a;
    logic b;
    logic c;
    logic d;
    logic y;
    if (a) begin if (b) y = c; end else begin y = d; end
endmodule
)");
    CHECK(result);
}
