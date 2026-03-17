// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("SignalAssignZ: violation case 1") {
    auto result = runCheckTest("SignalAssignZ", R"(
module top ;
    logic a;
    logic b;
    assign a = 1'bz;
     assign b=a;         //violation for b
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SignalAssignZ: violation case 2") {
    auto result = runCheckTest("SignalAssignZ", R"(
module top ;
    logic a;
    logic b;
    assign a = 1'bz;
     assign a = 1'b0;
     assign b=a;          //violation for b as above two                          statements are concurrent
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SignalAssignZ: violation case 3") {
    auto result = runCheckTest("SignalAssignZ", R"(
module top ;
    logic a;
    logic b;
    assign b = a;      //violation for b
     assign a = 1'bz;
     assign a = 1'b0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SignalAssignZ: violation case 4") {
    auto result = runCheckTest("SignalAssignZ", R"(
module top ;
    logic a;
    logic b;
    assign a = 1 ? 1'b0 : 1'bz;
     assign b = a;        // violation for b
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SignalAssignZ: violation case 5") {
    auto result = runCheckTest("SignalAssignZ", R"(
module top (
    input logic clk
);
    logic a;
    logic b;
    always @(clk)
        a <= 1'bz;

     assign b = a;        // violation for b
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SignalAssignZ: violation case 6") {
    auto result = runCheckTest("SignalAssignZ", R"(
module HA (a,b,s,c);
    input a,b;
    output s,c;
endmodule

module top (x,y,s,c);
    inout x,y;
    output s,c;
    assign x = 1'bz;
    assign y = 1'bz;
    HA ha1(x,y,s,c);       // violation for a and b                              (input ports in module HA)

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SignalAssignZ: pass case 1") {
    auto result = runCheckTest("SignalAssignZ", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("SignalAssignZ: pass case 2") {
    auto result = runCheckTest("SignalAssignZ", R"(
module child(input logic a, input logic b, input logic sel,
             input logic clk_i, input logic rst_ni, input logic addr,
             output logic y, output logic q_o);
    assign y = a;
    assign q_o = a;
endmodule

module top ;
    logic a;
    logic y;
    child u0(.a(a), .y(y));
endmodule
)");
    CHECK(result);
}

TEST_CASE("SignalAssignZ: pass case 3") {
    auto result = runCheckTest("SignalAssignZ", R"(
module top(input logic a, output logic y);
    always_comb begin
        y = (a === 1'bz);
    end
endmodule
)");
    CHECK(result);
}
