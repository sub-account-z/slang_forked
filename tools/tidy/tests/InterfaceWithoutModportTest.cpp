// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("InterfaceWithoutModport: violation case 1") {
    auto result = runCheckTest("InterfaceWithoutModport", R"(
module top ;
    logic a;
    Interface <interface_name> declaration does not have a modport definition
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("InterfaceWithoutModport: violation case 2") {
    auto result = runCheckTest("InterfaceWithoutModport", R"(
module top ;
    Interface connection <interface_instance_name> does not use modport
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("InterfaceWithoutModport: violation case 3") {
    auto result = runCheckTest("InterfaceWithoutModport", R"(
module top ;
    logic [7:0] bus;
    interface inf (input clk, rst);
    logic [7:0] status1;
    endinterface

    module top(input clk, rst);
    wire w1, w2, w3;
    inf bus(.*);//Interface used here
    test tInst(bus, w1, w2, w3);
    endmodule
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("InterfaceWithoutModport: violation case 4") {
    auto result = runCheckTest("InterfaceWithoutModport", R"(
module top(input clk, rst, W_R, output addr);
wire w1, w2, w3;

interface inf (input clk, rst, W_R, output addr);
logic [7:0] status1;
modport P1 (input addr, W_R, output status1);
modport P2 (output addr, W_R, input status1);
endinterface

inf bus(.*);
test tInst(bus, w1, w2);
test tInst2(bus.P1, w1, w2);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("InterfaceWithoutModport: pass case 1") {
    auto result = runCheckTest("InterfaceWithoutModport", R"(
module m(input logic a, output logic y); endmodule
)");
    CHECK(result);
}

TEST_CASE("InterfaceWithoutModport: pass case 2") {
    auto result = runCheckTest("InterfaceWithoutModport", R"(
module m(input logic [7:0] a, output logic [7:0] y); endmodule
)");
    CHECK(result);
}
