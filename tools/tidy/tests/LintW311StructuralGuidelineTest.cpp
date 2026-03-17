// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW311StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW311StructuralGuideline", R"(
module top;
    logic [3:0] u;
    real r;
    initial u = r + 1.0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW311StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW311StructuralGuideline", R"(
module top;
    logic [3:0] u;
    real r;
    initial u = logic'(r);
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW311StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW311StructuralGuideline", R"(
module top;
    logic data;
    real r;

    always_comb begin
        data = logic'(r);
    end
endmodule
)");
    CHECK(result);
}
