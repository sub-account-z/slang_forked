// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("PartSelectRangeValidity: violation case 1") {
    auto result = runCheckTest("PartSelectRangeValidity", R"(
module top ;
    logic y;
    logic [7:0] data; assign y = data[8:5];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("PartSelectRangeValidity: violation case 2") {
    auto result = runCheckTest("PartSelectRangeValidity", R"(
module top ;
    logic y;
    logic [7:0] data; assign y = data[9:8];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("PartSelectRangeValidity: violation case 3") {
    auto result = runCheckTest("PartSelectRangeValidity", R"(
module top ;
    logic y;
    logic [7:0] data;
    logic [2:0] idx;
    assign y = data[idx +: 16];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("PartSelectRangeValidity: pass case 1") {
    auto result = runCheckTest("PartSelectRangeValidity", R"(
module top ;
    logic y;
    logic [7:0] data; assign y = data[7:4];
endmodule
)");
    CHECK(result);
}

TEST_CASE("PartSelectRangeValidity: pass case 2") {
    auto result = runCheckTest("PartSelectRangeValidity", R"(
module top ;
    logic y;
    logic [15:0] data; assign y = data[idx +: 8];
endmodule
)");
    CHECK(result);
}

TEST_CASE("PartSelectRangeValidity: pass case 3") {
    auto result = runCheckTest("PartSelectRangeValidity", R"(
module top ;
    logic [31:0] registers [1:31];
    logic [4:0] addr;
    logic [31:0] y;
    assign y = registers[addr];
endmodule
)");
    CHECK(result);
}
