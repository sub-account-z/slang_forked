// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW415aStructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic inp, input logic a, output logic [3:0] b);
  always_comb begin
    if (inp) begin
      b = {4{a}};
      b[2] = 1'b0;
    end
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic a, input logic b, input logic in1, input logic in2, output logic out);
  always_comb begin
    if (a)
      out = in1;
    if (b)
      out = in2;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 3") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic clk, input logic in1, input logic in2, output logic out1);
  always_ff @(posedge clk) begin
    out1 <= in1;
    out1 <= in2;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic sel, input logic in1, output logic out);
  always_comb begin
    out = 1'b0;
    if (sel)
      out = in1;
  end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW415aStructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic a, input logic b, output logic y, output logic z);
  always_comb begin
    y = a;
    z = b;
  end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW415aStructuralGuideline: pass case 3") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic sel, input logic in1, input logic in2, output logic out);
  always_comb begin
    if (sel)
      out = in1;
    if (!sel)
      out = in2;
  end
endmodule
")");
    CHECK(result);
}

TEST_CASE("LintW415aStructuralGuideline: pass case 4") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic [1:0] sel, input logic in1, input logic in2, output logic out);
  always_comb begin
    if (sel == 2'd0)
      out = in1;
    if (sel == 2'd1)
      out = in2;
  end
endmodule
")");
    CHECK(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 4") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic sel, input logic [3:0] in1, output logic [3:0] out);
  always_comb begin
    out = 4'b0000;
    if (sel)
      out[1] = in1[1];
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 5") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic in1, input logic in2, output logic out);
  always_comb begin
    out = in1;
    out = in2;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 6") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic sel, input logic in1, input logic in2, output logic out);
  always_comb begin
    out = in1;
    if (sel)
      out = in2;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 7") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic a, input logic b, input logic in1, input logic in2, output logic out);
  always_comb begin
    if (a)
      out = in1;
    if (b)
      out = in2;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 8") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic a, input logic in1, input logic in2, output logic out);
  always_comb begin
    if (a)
      out = in1;
    if (a)
      out = in2;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 9") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic a, input logic in1, input logic in2, output logic out);
  always_comb begin
    if (a) begin
      out = in1;
      out = in2;
    end
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 10") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic in1, input logic in2, output logic [1:0] out);
  always_comb begin
    out[0] = in1;
    out[1] = in2;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 11") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic [1:0] in1, input logic [1:0] in2, output logic [3:0] out);
  always_comb begin
    out[1:0] = in1;
    out[3:2] = in2;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 12") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic in1, input logic in2, output logic [3:0] out);
  always_comb begin
    out[0] = in1;
    out = {3'b000, in2};
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 13") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic in1, input logic in2, output logic [3:0] out);
  always_comb begin
    out = {3'b000, in1};
    out[0] = in2;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 14") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic clk, input logic in1, input logic in2, output logic out);
  always_ff @(posedge clk) begin
    out <= in1;
    out <= in2;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 15") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic clk, input logic sel, input logic in1, input logic in2, output logic out);
  always_ff @(posedge clk) begin
    if (sel)
      out <= in1;
    out <= in2;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 16") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic clk, input logic a, input logic b, input logic in1, input logic in2, output logic out);
  always_ff @(posedge clk) begin
    if (a)
      out <= in1;
    if (b)
      out <= in2;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 17") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic [1:0] sel, input logic other, input logic in1, input logic in2, output logic out);
  always_comb begin
    if (sel == 2'd0)
      out = in1;
    if (other)
      out = in2;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 18") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic [1:0] sel, input logic flag, input logic in1, input logic in2, output logic out);
  always_comb begin
    if (sel != 2'd0)
      out = in1;
    if (flag)
      out = in2;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 19") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic sel, input logic flag, input logic in1, input logic in2, output logic [1:0] out);
  always_comb begin
    if (sel)
      out[0] = in1;
    if (flag)
      out[1] = in2;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 20") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic sel, input logic flag, input logic [1:0] in1, input logic [1:0] in2, output logic [3:0] out);
  always_comb begin
    if (sel)
      out[1:0] = in1;
    if (flag)
      out[3:2] = in2;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 21") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic sel, input logic flag, input logic in1, input logic in2, output logic out);
  always_comb begin
    if (sel)
      out = in1;
    if (flag) begin
      out = in2;
    end
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 22") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic sel, input logic in1, input logic in2, input logic in3, output logic out);
  always_comb begin
    if (sel)
      out = in1;
    out = in2;
    out = in3;
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW415aStructuralGuideline: violation case 23") {
    auto result = runCheckTest("LintW415aStructuralGuideline", R"(
module top(input logic sel, input logic in1, input logic in2, input logic in3, output logic out);
  always_comb begin
    if (sel)
      out = in1;
    else
      out = in2;
    out = in3;
  end
endmodule
)");
    CHECK_FALSE(result);
}
