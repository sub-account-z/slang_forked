// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC022361StructuralGuideline: violation case 1") {
    auto result = runCheckTest("STARC022361StructuralGuideline", R"(
module top(input logic clk_i, input logic rst_ni);
  logic d1, d2, q1, q2;
  always_ff @(posedge clk_i or negedge rst_ni) begin
    if (!rst_ni) begin
      q1 <= 1'b0;
    end else begin
      q1 <= d1;
      q2 <= d2;
    end
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC022361StructuralGuideline: pass case 1") {
    auto result = runCheckTest("STARC022361StructuralGuideline", R"(
module top(input logic clk_i, input logic rst_ni);
  logic d1, d2, q1, q2;
  always_ff @(posedge clk_i or negedge rst_ni) begin
    if (!rst_ni) begin
      q1 <= 1'b0;
      q2 <= 1'b0;
    end else begin
      q1 <= d1;
      q2 <= d2;
    end
  end
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC022361StructuralGuideline: pass case 2") {
    auto result = runCheckTest("STARC022361StructuralGuideline", R"(
module top(input logic clk_i, input logic rst_ni);
  logic d1, d2, q1, q2;
  always_ff @(posedge clk_i or negedge rst_ni) begin
    if (!rst_ni) begin
      q1 <= 1'b0;
      q2 <= 1'b0;
    end else if (d1) begin
      q1 <= d1;
      q2 <= d2;
    end else begin
      q1 <= d2;
      q2 <= d1;
    end
  end
endmodule
)");
    CHECK(result);
}
