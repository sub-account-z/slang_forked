// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ScopedVariableUsedBeforeDefine: violation case 1") {
    auto result = runCheckTest("ScopedVariableUsedBeforeDefine", R"(
module top ;
    typedef struct {
         logic q1;
         logic q2;
         } s1;

       always @(posedge ck) begin
      ms1.q1 <= d1; // violation
       end
       s1 ms1;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ScopedVariableUsedBeforeDefine: violation case 2") {
    auto result = runCheckTest("ScopedVariableUsedBeforeDefine", R"(
module mod_a(input i1,input i2,input ck);
integer a;
always @(posedge ck) begin
a <= i.x; //violation
end
inf i();
endmodule

interface inf();
int x = 0;
endinterface
)");
    CHECK_FALSE(result);
}

TEST_CASE("ScopedVariableUsedBeforeDefine: pass case 1") {
    auto result = runCheckTest("ScopedVariableUsedBeforeDefine", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("ScopedVariableUsedBeforeDefine: pass case 2") {
    auto result = runCheckTest("ScopedVariableUsedBeforeDefine", R"(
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

TEST_CASE("ScopedVariableUsedBeforeDefine: pass case 3") {
    auto result = runCheckTest("ScopedVariableUsedBeforeDefine", R"(
module top;
    typedef struct packed {
        logic q1;
        logic q2;
    } s1;

    s1 ms1;

    always_comb begin
        ms1.q1 = 1'b0;
    end
endmodule
)" );
    CHECK(result);
}
