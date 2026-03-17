// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021114NamingConvention: violation case 1") {
    auto result = runCheckTest("STARC021114NamingConvention", R"(
module top;
    logic \function ;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021114NamingConvention: pass case 1") {
    auto result = runCheckTest("STARC021114NamingConvention", R"(
module top ;
    logic clk_i;
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC021114NamingConvention: pass case 2") {
    auto result = runCheckTest("STARC021114NamingConvention", R"(
module top ;
    logic rst_ni;
endmodule
)");
    CHECK(result);
}
