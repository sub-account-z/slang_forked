// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC051113NamingConvention: violation case 1") {
    auto result = runCheckTest("STARC051113NamingConvention", R"(
module top ;
    logic \module ;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC051113NamingConvention: violation case 2") {
    auto result = runCheckTest("STARC051113NamingConvention", R"(
module top ;
    logic \signal ;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC051113NamingConvention: violation case 3") {
    auto result = runCheckTest("STARC051113NamingConvention", R"(
module top ;
    logic ok_name;
    logic \process ;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC051113NamingConvention: pass case 1") {
    auto result = runCheckTest("STARC051113NamingConvention", R"(
module top ;
    logic clk_i;
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC051113NamingConvention: pass case 2") {
    auto result = runCheckTest("STARC051113NamingConvention", R"(
module top ;
    logic rst_ni;
endmodule
)");
    CHECK(result);
}
