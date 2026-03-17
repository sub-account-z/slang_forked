// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("DirectiveCheck: violation case 1") {
    auto result = runCheckTest("DirectiveCheck", R"(
module top;
`ifdef USE_ALT
    logic a;
`endif
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("DirectiveCheck: pass case 1") {
    auto result = runCheckTest("DirectiveCheck", R"(
module m(input logic a, output logic y);
    always_comb begin
        y = '0;
        if (a)
            y = 1'b1;
    end
endmodule
)");
    CHECK(result);
}

TEST_CASE("DirectiveCheck: pass case 2") {
    auto result = runCheckTest("DirectiveCheck", R"(
package p;
    localparam int WIDTH = 8;
endpackage

module top;
    logic [p::WIDTH-1:0] data;
endmodule
)");
    CHECK(result);
}
