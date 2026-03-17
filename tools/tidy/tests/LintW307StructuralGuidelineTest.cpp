// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW307StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW307StructuralGuideline", R"(
module top;
    logic [7:0] data;
    real r;

    always_comb begin
        r = data + 8'h1;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW307StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW307StructuralGuideline", R"(
module top;
    logic [7:0] data;
    real r;

    always_comb begin
        r = real'(data);
    end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW307StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW307StructuralGuideline", R"(
module top;
    logic data;
    real r;

    always_comb begin
        r = data;
    end
endmodule
)");
    CHECK(result);
}
