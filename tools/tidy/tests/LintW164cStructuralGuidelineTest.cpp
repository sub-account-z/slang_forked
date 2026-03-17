// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW164cStructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW164cStructuralGuideline", R"(
module top(
  input logic [3:0] a,
  output logic [7:0] result
);
  assign result = a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW164cStructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW164cStructuralGuideline", R"(
module top(
  input logic [7:0] a,
  output logic [15:0] result
);
  assign result = a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW164cStructuralGuideline: violation case 3") {
    auto result = runCheckTest("LintW164cStructuralGuideline", R"(
module top(
  input logic [2:0] a,
  output logic [4:0] result
);
  assign result = a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW164cStructuralGuideline: violation case 4") {
    auto result = runCheckTest("LintW164cStructuralGuideline", R"(
module top(
  input logic a,
  output logic [9:0] result
);
  assign result = a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW164cStructuralGuideline: violation case 5") {
    auto result = runCheckTest("LintW164cStructuralGuideline", R"(
module top(
  input logic [5:0] a,
  output logic [12:0] result
);
  assign result = a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW164cStructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW164cStructuralGuideline", R"(
module top(
  input logic [7:0] a,
  output logic [7:0] result
);
  assign result = a;
endmodule
)");
    CHECK(result);
}
