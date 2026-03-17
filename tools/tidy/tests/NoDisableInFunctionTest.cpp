// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NoDisableInFunction: violation case 1") {
    auto result = runCheckTest("NoDisableInFunction", R"(
module top;
    function automatic logic foo(input logic a);
        if (!a)
            disable foo;
        foo = a;
    endfunction
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NoDisableInFunction: pass case 1") {
    auto result = runCheckTest("NoDisableInFunction", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("NoDisableInFunction: pass case 2") {
    auto result = runCheckTest("NoDisableInFunction", R"(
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
