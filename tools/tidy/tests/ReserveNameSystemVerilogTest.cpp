// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ReserveNameSystemVerilog: violation case 1") {
    auto result = runCheckTest("ReserveNameSystemVerilog", R"(
module top ;
    logic \logic ;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ReserveNameSystemVerilog: violation case 2") {
    auto result = runCheckTest("ReserveNameSystemVerilog", R"(
module top ;
    logic \always_ff ;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ReserveNameSystemVerilog: violation case 3") {
    auto result = runCheckTest("ReserveNameSystemVerilog", R"(
module top ;
    logic data_i;
    logic \input ;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ReserveNameSystemVerilog: pass case 1") {
    auto result = runCheckTest("ReserveNameSystemVerilog", R"(
module top ;
    logic clk_i;
endmodule
)");
    CHECK(result);
}

TEST_CASE("ReserveNameSystemVerilog: pass case 2") {
    auto result = runCheckTest("ReserveNameSystemVerilog", R"(
module top ;
    logic rst_ni;
endmodule
)");
    CHECK(result);
}
