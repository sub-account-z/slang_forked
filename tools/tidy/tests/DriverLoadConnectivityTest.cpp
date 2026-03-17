// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("DriverLoadConnectivity: violation case 1") {
    auto result = runCheckTest("DriverLoadConnectivity", R"(
module child(input logic sig, output logic y);
    assign y = sig;
endmodule

module top;
    logic sig;
    logic y;
    child u0(.sig(sig), .y(y));
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("DriverLoadConnectivity: pass case 1") {
    auto result = runCheckTest("DriverLoadConnectivity", R"(
module top ;
    logic a;
    logic y;
    logic sig; assign sig = a; assign y = sig;
endmodule
)");
    CHECK(result);
}

TEST_CASE("DriverLoadConnectivity: pass case 2") {
    auto result = runCheckTest("DriverLoadConnectivity", R"(
module child(input logic sig, output logic y);
    assign y = sig;
endmodule

module top;
    logic a;
    logic y;
    logic sig;
    assign sig = a;
    child u0(.sig(sig), .y(y));
endmodule
)");
    CHECK(result);
}

TEST_CASE("DriverLoadConnectivity: pass case 3") {
    auto result = runCheckTest("DriverLoadConnectivity", R"(
module child(input logic clk, output logic y);
    assign y = clk;
endmodule

module top(input logic clk, output logic y);
    child u0(.clk(clk), .y(y));
endmodule
)");
    CHECK(result);
}
