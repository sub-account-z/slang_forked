// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW496bTristateUsage: violation case 1") {
    auto result = runCheckTest("LintW496bTristateUsage", R"(
module top(input logic sel, input logic in1, input logic in2, output logic out);
always_comb begin
    case (sel)
    1'b0 : out = in1;
    1'bz : out = in2;
    default: out = 1'b0;
    endcase
end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW496bTristateUsage: violation case 2") {
    auto result = runCheckTest("LintW496bTristateUsage", R"(
module top(out,in1,in2);
output out;
reg out,sel;
input in1,in2;

     always @(sel)
     case (sel)
     1'b0 : out = in1;
     1'bz : out = in2;  
   endcase

endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW496bTristateUsage: pass case 1") {
    auto result = runCheckTest("LintW496bTristateUsage", R"(
module top ;
    logic a;
    logic b;
    logic sel;
    logic y;
    assign y = sel ? a : b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW496bTristateUsage: pass case 2") {
    auto result = runCheckTest("LintW496bTristateUsage", R"(
module top ;
    logic y;
    output logic [7:0] y;
endmodule
)");
    CHECK(result);
}
