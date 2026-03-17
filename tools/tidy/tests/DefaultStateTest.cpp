// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("DefaultState: violation case 1") {
    auto result = runCheckTest("DefaultState", R"(
module top(
  input logic clk_i,
  input logic rst_ni,
  input logic [1:0] sel,
  output logic [7:0] data_o
);
  always_comb begin
    case (sel)
      2'b00: data_o = 8'h01;
      2'b01: data_o = 8'h02;
      2'b10: data_o = 8'h03;
    endcase
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("DefaultState: violation case 2") {
    auto result = runCheckTest("DefaultState", R"(
module top(
  input logic [1:0] state_i,
  output logic valid_o
);
  always_comb begin
    unique case (state_i)
      2'b00: valid_o = 1'b0;
      2'b01: valid_o = 1'b1;
    endcase
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("DefaultState: pass case 1") {
    auto result = runCheckTest("DefaultState", R"(
module top(
  input logic clk_i,
  input logic rst_ni,
  input logic [1:0] sel,
  output logic [7:0] data_o
);
  always_comb begin
    case (sel)
      2'b00: data_o = 8'h01;
      2'b01: data_o = 8'h02;
      2'b10: data_o = 8'h03;
      default: data_o = 8'h00;
    endcase
  end
endmodule
)");
    CHECK(result);
}
