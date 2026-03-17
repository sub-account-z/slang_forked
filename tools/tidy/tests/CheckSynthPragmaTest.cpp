// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("CheckSynthPragma: violation case 1") {
    auto result = runCheckTest("CheckSynthPragma", R"(
module top;
    // synthesis translate_off
    assign unused = 1'b0;
    // synthesis translate_on
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("CheckSynthPragma: violation case 2") {
    auto result = runCheckTest("CheckSynthPragma", R"(
module top;
    /* cadence translate_off */
    assign unused = 1'b0;
    /* cadence translate_on */
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("CheckSynthPragma: violation case 3") {
    auto result = runCheckTest("CheckSynthPragma", R"(
module top;
    // vendorx translate_off
    assign unused = 1'b0;
    // vendorx translate_on
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("CheckSynthPragma: pass case 1") {
    auto result = runCheckTest("CheckSynthPragma", R"(
module top;
    // synopsys translate_off
    assign unused = 1'b0;
    // synopsys translate_on
endmodule
)");
    CHECK(result);
}

TEST_CASE("CheckSynthPragma: pass case 2") {
    auto result = runCheckTest("CheckSynthPragma", R"(
module top;
    /* pragma translate_off */
    assign unused = 1'b0;
    /* pragma translate_on */
endmodule
)");
    CHECK(result);
}
