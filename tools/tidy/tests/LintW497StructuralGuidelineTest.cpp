// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW497StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW497StructuralGuideline", R"(
module top;
  logic [7:0] bus;
  always_comb begin
    bus[3:0] = 4'hF;  // not all bits of bus set
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW497StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW497StructuralGuideline", R"(
module top(input logic sel);
  logic [7:0] bus;
  always_comb begin
    if (sel)
      bus[3:0] = 4'hA;
    else
      bus[7:4] = 4'h5;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW497StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW497StructuralGuideline", R"(
module top;
  logic [7:0] bus;
  always_comb begin
    bus = 8'hFF;
  end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW497StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW497StructuralGuideline", R"(
module top;
  logic [7:0] bus;
  always_comb begin
    bus[3:0] = 4'hA;
    bus[7:4] = 4'h5;
  end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW497StructuralGuideline: pass case 3") {
    auto result = runCheckTest("LintW497StructuralGuideline", R"(
module top(
  input logic clk,
  input logic rst_n,
  input logic stall,
  input logic [7:0] data,
  output logic [7:0] bus
);
  always_ff @(posedge clk or negedge rst_n) begin
    if (!rst_n)
      bus <= '0;
    else if (!stall)
      bus <= data;
  end
endmodule
)");
    CHECK(result);
}
