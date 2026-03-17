// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW450LMultiBitLatchEnable: violation case 1") {
    auto result = runCheckTest("LintW450LMultiBitLatchEnable", R"(
module top (enable, data, out);
  input    [3:0] enable;
  input    data;
  output   out;
  reg q;
  always @(enable or data)
if (enable)
      q <= data;
  assign out = q;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW450LMultiBitLatchEnable: pass case 1") {
    auto result = runCheckTest("LintW450LMultiBitLatchEnable", R"(
module top ;
    logic d;
    logic en;
    logic q;
    always_comb begin q = 1'b0; if (en) q = d; end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW450LMultiBitLatchEnable: pass case 2") {
    auto result = runCheckTest("LintW450LMultiBitLatchEnable", R"(
module top ;
    logic a;
    logic b;
    logic sel;
    logic y;
    always_comb unique case (sel) 1'b0: y = a; 1'b1: y = b; endcase
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW450LMultiBitLatchEnable: violation case 2") {
    auto result = runCheckTest("LintW450LMultiBitLatchEnable", R"(
module top;
    logic [1:0] en;
    logic d;
    logic q;
    always_latch begin
        if (en)
            q <= d;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW450LMultiBitLatchEnable: pass case 3") {
    auto result = runCheckTest("LintW450LMultiBitLatchEnable", R"(
module top;
    logic en;
    logic d;
    logic q;
    always_latch begin
        if (en)
            q <= d;
    end
endmodule
)");
    CHECK(result);
}
