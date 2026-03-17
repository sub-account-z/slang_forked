// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC0221114StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC0221114StructuralGuideline", R"(
module top(input logic clk_i, input logic rst_ni);
  typedef enum logic [5:0] {
    S0 = 6'd0,
    S1 = 6'd1,
    S2 = 6'd2,
    S3 = 6'd3,
    S4 = 6'd4,
    S5 = 6'd5,
    S6 = 6'd6,
    S7 = 6'd7,
    S8 = 6'd8,
    S9 = 6'd9,
    S10 = 6'd10,
    S11 = 6'd11,
    S12 = 6'd12,
    S13 = 6'd13,
    S14 = 6'd14,
    S15 = 6'd15,
    S16 = 6'd16,
    S17 = 6'd17,
    S18 = 6'd18,
    S19 = 6'd19,
    S20 = 6'd20,
    S21 = 6'd21,
    S22 = 6'd22,
    S23 = 6'd23,
    S24 = 6'd24,
    S25 = 6'd25,
    S26 = 6'd26,
    S27 = 6'd27,
    S28 = 6'd28,
    S29 = 6'd29,
    S30 = 6'd30,
    S31 = 6'd31,
    S32 = 6'd32,
    S33 = 6'd33,
    S34 = 6'd34,
    S35 = 6'd35,
    S36 = 6'd36,
    S37 = 6'd37,
    S38 = 6'd38,
    S39 = 6'd39,
    S40 = 6'd40,
    S41 = 6'd41
  } state_t;  // more than 40 FSM states
  state_t state;
  always_ff @(posedge clk_i or negedge rst_ni)
    if (!rst_ni) state <= S0;
    else state <= state;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC0221114StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC0221114StructuralGuideline", R"(
module top(input logic clk_i, input logic rst_ni);
  typedef enum logic [2:0] {IDLE, RUN, DONE} state_t;
  state_t state;
  always_ff @(posedge clk_i or negedge rst_ni)
    if (!rst_ni) state <= IDLE;
    else state <= state;
endmodule
)");
    CHECK(result);
}
