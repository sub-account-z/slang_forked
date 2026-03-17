// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("UniqueCase: violation case 1") {
    auto result = runCheckTest("UniqueCase", R"(
module top ;
    logic sel;
    unique case (sel)  // synopsys full_case
    endcase
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("UniqueCase: violation case 2") {
    auto result = runCheckTest("UniqueCase", R"(
module top ;
    logic sel;
    unique case (sel)  //synopsys parallel_case
    endcase
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("UniqueCase: violation case 3") {
    auto result = runCheckTest("UniqueCase", R"(
module top ;
    logic sel;
    priority case (sel)  // synopsys full_case
    endcase
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("UniqueCase: violation case 4") {
    auto result = runCheckTest("UniqueCase", R"(
module top ;
    logic sel;
    priority case (sel)
    //synopsys parallsel_case full_case
    endcase
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("UniqueCase: violation case 5") {
    auto result = runCheckTest("UniqueCase", R"(
module top ;
    logic sel;
    unique0 case (sel) // synopsys full_case
    endcase
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("UniqueCase: violation case 6") {
    auto result = runCheckTest("UniqueCase", R"(
module top ;
    logic sel;
    unique0 case (sel) //synopsys parallel_case
    Endcase
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("UniqueCase: pass case 1") {
    auto result = runCheckTest("UniqueCase", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("UniqueCase: pass case 2") {
    auto result = runCheckTest("UniqueCase", R"(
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
