// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW312StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW312StructuralGuideline", R"(
module top;
    logic data;
    real realval;

    always_comb begin
        data = realval + 1.0;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW312StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW312StructuralGuideline", R"(
module top;
    logic data;
    real realval;

    always_comb begin
        data = logic'(realval);
    end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW312StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW312StructuralGuideline", R"(
module top;
    logic [3:0] data;
    real realval;

    always_comb begin
        data = realval;
    end
endmodule
)");
    CHECK(result);
}
