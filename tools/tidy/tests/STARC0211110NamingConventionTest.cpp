// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC0211110NamingConvention: violation case 1") {
    auto result = runCheckTest("STARC0211110NamingConvention", R"(
module top ;
    logic CLK;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC0211110NamingConvention: violation case 2") {
    auto result = runCheckTest("STARC0211110NamingConvention", R"(
module top ;
    logic resetSignal;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC0211110NamingConvention: violation case 3") {
    auto result = runCheckTest("STARC0211110NamingConvention", R"(
module top;
    logic clk;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC0211110NamingConvention: pass case 1") {
    auto result = runCheckTest("STARC0211110NamingConvention", R"(
module top ;
    logic clk_i;
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC0211110NamingConvention: pass case 2") {
    auto result = runCheckTest("STARC0211110NamingConvention", R"(
module top ;
    logic rst_ni;
endmodule
)");
    CHECK(result);
}
