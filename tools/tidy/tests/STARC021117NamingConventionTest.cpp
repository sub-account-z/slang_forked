// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021117NamingConvention: violation case 1") {
    auto result = runCheckTest("STARC021117NamingConvention", R"(
module top(
  input logic clk,
  input logic rst,
  input logic d,
  output logic q
);
  always_ff @(posedge clk or negedge rst) begin
    if (!rst)
      q <= 1'b0;
    else
      q <= d;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021117NamingConvention: violation case 2") {
    auto result = runCheckTest("STARC021117NamingConvention", R"(
module top(
  input logic clk,
  input logic reset,
  input logic d,
  output logic q
);
  always_ff @(posedge clk or negedge reset) begin
    if (!reset)
      q <= 1'b0;
    else
      q <= d;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021117NamingConvention: violation case 3") {
    auto result = runCheckTest("STARC021117NamingConvention", R"(
module top(
  input logic clk,
  input logic clear,
  input logic d,
  output logic q
);
  always_ff @(posedge clk or negedge clear) begin
    if (!clear)
      q <= 1'b0;
    else
      q <= d;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021117NamingConvention: violation case 4") {
    auto result = runCheckTest("STARC021117NamingConvention", R"(
module top(
  input logic clk,
  input logic clear_async,
  input logic d,
  output logic q
);
  always_ff @(posedge clk or negedge clear_async) begin
    if (!clear_async)
      q <= 1'b0;
    else
      q <= d;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021117NamingConvention: violation case 5") {
    auto result = runCheckTest("STARC021117NamingConvention", R"(
module top(
  input logic clk,
  input logic reset_async,
  input logic d,
  output logic q
);
  always_ff @(posedge clk or negedge reset_async) begin
    if (!reset_async)
      q <= 1'b0;
    else
      q <= d;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021117NamingConvention: violation case 6") {
    auto result = runCheckTest("STARC021117NamingConvention", R"(
module top(
  input logic clk,
  input logic scan_reset,
  input logic d,
  output logic q
);
  always_ff @(posedge clk or negedge scan_reset) begin
    if (!scan_reset)
      q <= 1'b0;
    else
      q <= d;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021117NamingConvention: pass case 1") {
  auto result = runCheckTest("STARC021117NamingConvention", R"(
module top(
  input logic clk_i,
  input logic rst_ni,
  input logic d_i,
  output logic q_o
);
  always_ff @(posedge clk_i or negedge rst_ni) begin
    if (!rst_ni)
      q_o <= 1'b0;
    else
      q_o <= d_i;
  end
endmodule
)");
    CHECK(result);
}
