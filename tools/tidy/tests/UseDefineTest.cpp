// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("UseDefine: violation case 1") {
    auto result = runCheckTest("UseDefine", R"(
module top ;
    reg [1:0] C_STATE, N_STATE;
    reg [2:0] FSMOUT;
    always @(*) begin
      case(C_STATE)
        2'b00: begin FSMOUT = 3'b111; N_STATE = 2'b01; end
        default: begin FSMOUT = 3'b000; N_STATE = 2'b00; end
      endcase
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("UseDefine: pass case 1") {
    auto result = runCheckTest("UseDefine", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("UseDefine: pass case 2") {
    auto result = runCheckTest("UseDefine", R"(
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

TEST_CASE("UseDefine: pass case 3") {
        auto result = runCheckTest("UseDefine", R"(
module top;
        localparam logic [1:0] S_IDLE = 2'b00;
        localparam logic [1:0] S_BUSY = 2'b01;
        logic [1:0] C_STATE;
        logic next_flag;

        always_comb begin
            case (C_STATE)
                S_IDLE: next_flag = 1'b0;
                S_BUSY: next_flag = 1'b1;
                default: next_flag = 1'b0;
            endcase
        end
endmodule
)");
        CHECK(result);
}
