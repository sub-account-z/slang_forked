// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW208LexicalAndPragmaStyle: violation case 1") {
    auto result = runCheckTest("LintW208LexicalAndPragmaStyle", R"(
module top ;
    logic a, y;
    // synopsys translate_on
    assign y = a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW208LexicalAndPragmaStyle: violation case 2") {
    auto result = runCheckTest("LintW208LexicalAndPragmaStyle", R"(
module top ;
    logic a, y;
    // synopsys translate_off
    assign y = a;
    // synopsys translate_on
    // synopsys translate_on
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW208LexicalAndPragmaStyle: pass case 1") {
    auto result = runCheckTest("LintW208LexicalAndPragmaStyle", R"(
module top ;
    logic a, y;
    // synopsys translate_off
    assign y = a;
    // synopsys translate_on
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW208LexicalAndPragmaStyle: pass case 2") {
    auto result = runCheckTest("LintW208LexicalAndPragmaStyle", R"(
module top ;
    logic a, y;
    // synopsys translate_off
    assign y = a;
    // synopsys translate_on
    // synopsys translate_off
    assign y = a;
    // synopsys translate_on
endmodule
)");
    CHECK(result);
}
