// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ReserveName: violation case 1") {
    auto result = runCheckTest("ReserveName", R"(
module top(
    input logic VDD
);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ReserveName: violation case 2") {
    auto result = runCheckTest("ReserveName", R"(
module top;
    logic gnd;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ReserveName: violation case 3") {
    auto result = runCheckTest("ReserveName", R"(
module child;
endmodule

module top;
    child VREF();
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ReserveName: pass case 1") {
    auto result = runCheckTest("ReserveName", R"(
module top ;
    logic clk_i;
endmodule
)");
    CHECK(result);
}

TEST_CASE("ReserveName: pass case 2") {
    auto result = runCheckTest("ReserveName", R"(
module top ;
    logic rst_ni;
endmodule
)");
    CHECK(result);
}
