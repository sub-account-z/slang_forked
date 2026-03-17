// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("NestedCellDefine: violation case 1") {
    auto result = runCheckTest("NestedCellDefine", R"(
module top ;
    `celldefine
    module cell_a;
    `celldefine  // nested celldefine
    endmodule
    `endcelldefine
    `endcelldefine
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("NestedCellDefine: pass case 1") {
    auto result = runCheckTest("NestedCellDefine", R"(
module top ;
    `celldefine
    module cell_a;
    endmodule
    `endcelldefine
endmodule
)");
    CHECK(result);
}
