// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW159ConstantCondition: violation case 1") {
    auto result = runCheckTest("LintW159ConstantCondition", R"(
module top;
    logic a, b, y;
    always_comb begin
        if (1'b0)
            y = a;
        else
            y = b;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW159ConstantCondition: violation case 2") {
    auto result = runCheckTest("LintW159ConstantCondition", R"(
module top;
    initial begin
        while (1'b1) begin end
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW159ConstantCondition: violation case 3") {
    auto result = runCheckTest("LintW159ConstantCondition", R"(
module top;
    logic sel;
    logic y;
    assign y = sel && 1'b0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW159ConstantCondition: pass case 1") {
    auto result = runCheckTest("LintW159ConstantCondition", R"(
module top;
    logic a, b, sel, y;
    always_comb begin
        if (sel)
            y = a;
        else
            y = b;
    end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW159ConstantCondition: pass case 2") {
    auto result = runCheckTest("LintW159ConstantCondition", R"(
module top;
    logic a, b, en, y;
    assign y = en ? a : b;
endmodule
)");
    CHECK(result);
}
