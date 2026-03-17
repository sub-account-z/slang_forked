// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("PartConnPort: violation case 1") {
    auto result = runCheckTest("PartConnPort", R"(
module lower (in, out);
  input in;
  output out;
endmodule

module top(inp1,out1);
  input inp1;
  output out1;

  lower inst1 ();
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("PartConnPort: pass case 1") {
    auto result = runCheckTest("PartConnPort", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("PartConnPort: pass case 2") {
    auto result = runCheckTest("PartConnPort", R"(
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
