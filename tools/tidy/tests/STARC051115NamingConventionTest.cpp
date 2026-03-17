// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("STARC051115NamingConvention: violation case 1") {
    auto result = runCheckTest("STARC051115NamingConvention", R"(
module top;
    logic data;
    logic DATA;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC051115NamingConvention: violation case 2") {
    auto result = runCheckTest("STARC051115NamingConvention", R"(
module top(
    input logic ready,
    output logic READY
);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC051115NamingConvention: violation case 3") {
    auto result = runCheckTest("STARC051115NamingConvention", R"(
module top;
    logic addr;
    logic Addr;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("STARC051115NamingConvention: pass case 1") {
    auto result = runCheckTest("STARC051115NamingConvention", R"(
module top ;
    logic clk_i;
endmodule
)");
    CHECK(result);
}

TEST_CASE("STARC051115NamingConvention: pass case 2") {
    auto result = runCheckTest("STARC051115NamingConvention", R"(
module top ;
    logic rst_ni;
endmodule
)");
    CHECK(result);
}
