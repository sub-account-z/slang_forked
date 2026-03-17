// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC021133NamingConvention: violation case 1") {
    auto result = runCheckTest("STARC021133NamingConvention", R"(
module top ;
    logic CLK;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021133NamingConvention: violation case 2") {
    auto result = runCheckTest("STARC021133NamingConvention", R"(
module top ;
    logic resetSignal;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021133NamingConvention: violation case 3") {
    auto result = runCheckTest("STARC021133NamingConvention", R"(
module top ;
    function automatic logic CalcValue(input logic data_i);
        CalcValue = data_i;
    endfunction
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC021133NamingConvention: pass case 1") {
    auto result = runCheckTest("STARC021133NamingConvention", R"(
module top ;
    logic clk_i;
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC021133NamingConvention: pass case 2") {
    auto result = runCheckTest("STARC021133NamingConvention", R"(
module top ;
    logic rst_ni;
endmodule
)");
    CHECK(result);
}
