// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("RedundantLogicalOp: violation case 1") {
    auto result = runCheckTest("RedundantLogicalOp", R"(
module top;
    logic a;
    logic b;
    logic y1, y2, y3;
    assign y1 = (a == b) && (a == b);
    assign y2 = a || 1'b1;
    assign y3 = a || 1'b0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("RedundantLogicalOp: violation case 2") {
    auto result = runCheckTest("RedundantLogicalOp", R"(
module top();
   logic a,b,out;
   assign out = (a || b) || (a || b);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("RedundantLogicalOp: pass case 1") {
    auto result = runCheckTest("RedundantLogicalOp", R"(
module top;
    logic a, b, y;
    assign y = a || b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("RedundantLogicalOp: pass case 2") {
    auto result = runCheckTest("RedundantLogicalOp", R"(
module top;
    logic a, b, c, y;
    assign y = (a || b) && c;
endmodule
)");
    CHECK(result);
}
