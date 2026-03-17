// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("MultipleFilesCellDefine: violation case 1") {
    auto result = runCheckTest("MultipleFilesCellDefine", R"(
module top ;
    `celldefine
    module cell_a;
    endmodule
    // celldefine scope continues into next file
    module cell_b;
    endmodule
    `endcelldefine
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("MultipleFilesCellDefine: pass case 1") {
    auto result = runCheckTest("MultipleFilesCellDefine", R"(
module top ;
    `celldefine
    module cell_a;
    endmodule
    `endcelldefine
endmodule
)");
    CHECK(result);
}
