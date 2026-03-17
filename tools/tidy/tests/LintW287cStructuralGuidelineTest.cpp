// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW287cStructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW287cStructuralGuideline", R"(
module child(inout wire pad);
endmodule

module top;
  wire pad;
  child u0();
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW287cStructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW287cStructuralGuideline", R"(
module child(inout wire pad);
endmodule

module top;
  wire pad;
  child u0(.pad());
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW287cStructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW287cStructuralGuideline", R"(
module m(input logic a, output logic y); always_comb begin y = 1'b0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW287cStructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW287cStructuralGuideline", R"(
module child(inout wire pad);
endmodule

module top;
    wire pad;
    child u0(.pad(pad));
endmodule
)");
    CHECK(result);
}
