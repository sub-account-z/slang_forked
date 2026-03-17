// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("OneModule: violation case 1") {
    auto result = runCheckTest("OneModule", R"(
module child;
endmodule

module top;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("OneModule: pass case 1") {
    auto result = runCheckTest("OneModule", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("OneModule: pass case 2") {
    auto result = runCheckTest("OneModule", R"(
module top;
    logic a;
    logic y;
    assign y = a;
endmodule
)");
    CHECK(result);
}

TEST_CASE("OneModule: pass case 3") {
    auto result = runCheckTest("OneModule", R"(
// module in a comment should not matter
module top;
endmodule
)");
    CHECK(result);
}
