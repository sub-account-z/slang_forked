// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NonConstCompare: violation case 1") {
    auto result = runCheckTest("NonConstCompare", R"(
module top (signal_a, signal_b, signal_c,signal_d);
  input logic signal_b, signal_c;
  output logic signal_a, signal_d;
  logic [3:0]signal_e;
  always_comb
    begin
    signal_a = signal_b ==? signal_c;
    end
  assign signal_d = signal_b inside {4'b0, signal_c};
  always_comb
    begin
      for (int i = 0; i < 4; i++) begin
      signal_e[i] = signal_b inside {4'b0, i};
      end
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NonConstCompare: pass case 1") {
    auto result = runCheckTest("NonConstCompare", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("NonConstCompare: pass case 2") {
    auto result = runCheckTest("NonConstCompare", R"(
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
