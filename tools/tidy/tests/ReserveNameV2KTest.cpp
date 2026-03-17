// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ReserveNameV2K: violation case 1") {
    auto result = runCheckTest("ReserveNameV2K", R"(
module top ;
    logic \generate ;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ReserveNameV2K: violation case 2") {
    auto result = runCheckTest("ReserveNameV2K", R"(
module top ;
    logic \endgenerate ;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ReserveNameV2K: violation case 3") {
    auto result = runCheckTest("ReserveNameV2K", R"(
module top ;
    logic clk_i;
    logic \config ;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ReserveNameV2K: pass case 1") {
    auto result = runCheckTest("ReserveNameV2K", R"(
module top ;
    logic clk_i;
endmodule
)");
    CHECK(result);
}

TEST_CASE("ReserveNameV2K: pass case 2") {
    auto result = runCheckTest("ReserveNameV2K", R"(
module top ;
    logic rst_ni;
endmodule
)");
    CHECK(result);
}
