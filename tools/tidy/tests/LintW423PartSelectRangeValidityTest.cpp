// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW423PartSelectRangeValidity: violation case 1") {
    auto result = runCheckTest("LintW423PartSelectRangeValidity", R"(
module top ;
    output dout;
    wire [0:0] dout;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW423PartSelectRangeValidity: pass case 1") {
    auto result = runCheckTest("LintW423PartSelectRangeValidity", R"(
module top ;
    output logic [0:0] dout;
    logic [0:0] dout;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW423PartSelectRangeValidity: pass case 2") {
    auto result = runCheckTest("LintW423PartSelectRangeValidity", R"(
module top ;
    logic y;
    logic [7:0] data; assign y = data[7:4];
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW423PartSelectRangeValidity: pass case 3") {
    auto result = runCheckTest("LintW423PartSelectRangeValidity", R"(
module top ;
    logic y;
    logic [15:0] data; assign y = data[idx +: 8];
endmodule
)");
    CHECK(result);
}
