// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW116StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW116StructuralGuideline", R"(
module top(
  input logic [7:0] a,
  input logic [3:0] b,
  output logic [7:0] sum
);
  assign sum = a + b;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW116StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW116StructuralGuideline", R"(
module top(
  input logic [15:0] data,
  input logic [7:0] mask,
  output logic [15:0] result
);
  assign result = data & mask;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW116StructuralGuideline: violation case 3") {
    auto result = runCheckTest("LintW116StructuralGuideline", R"(
module top(
  input logic [9:0] a,
  input logic [5:0] b,
  output logic [9:0] diff
);
  assign diff = a - b;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW116StructuralGuideline: violation case 4") {
    auto result = runCheckTest("LintW116StructuralGuideline", R"(
module top(
  input logic [7:0] data,
  input logic [3:0] scale,
  output logic [11:0] product
);
  assign product = data * scale;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW116StructuralGuideline: violation case 5") {
    auto result = runCheckTest("LintW116StructuralGuideline", R"(
module top(
  input logic [11:0] data,
  input logic [4:0] mask,
  output logic [11:0] result
);
  assign result = data ^ mask;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW116StructuralGuideline: violation case 6") {
    auto result = runCheckTest("LintW116StructuralGuideline", R"(
module top(
  input logic [13:0] data,
  input logic [5:0] div,
  output logic [13:0] result
);
  assign result = data / div;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW116StructuralGuideline: violation case 7") {
    auto result = runCheckTest("LintW116StructuralGuideline", R"(
module top(
  input logic [8:0] data,
  input logic [1:0] mask,
  output logic [8:0] result
);
  assign result = data | mask;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW116StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW116StructuralGuideline", R"(
module top(
  input logic [7:0] a,
  input logic [7:0] b,
  output logic [7:0] sum
);
  assign sum = a + b;
endmodule
)");
    CHECK(result);
}
