// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW467CaseAndControlFlowSafety: violation case 1") {
    auto result = runCheckTest("LintW467CaseAndControlFlowSafety", R"(
module top ;
    logic y;
    always_comb y = 1'b?;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW467CaseAndControlFlowSafety: violation case 2") {
    auto result = runCheckTest("LintW467CaseAndControlFlowSafety", R"(
module top ;
    logic [1:0] sel;
    logic y;
    always_comb begin
        if (sel == 2'b?)
            y = 1'b1;
        else
            y = 1'b0;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW467CaseAndControlFlowSafety: violation case 3") {
    auto result = runCheckTest("LintW467CaseAndControlFlowSafety", R"(
module top ;
    logic sel;
    logic y;
    always_comb begin
        y = 1'b0;
        unique case (sel)
            1'b0: y = 1'b1;
            default: y = 1'b?;
        endcase
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW467CaseAndControlFlowSafety: pass case 1") {
    auto result = runCheckTest("LintW467CaseAndControlFlowSafety", R"(
module top ;
    logic [1:0] sel;
    logic y;
    always_comb begin
        unique casez (sel)
            2'b?0: y = 1'b1;
            default: y = 1'b0;
        endcase
    end
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW467CaseAndControlFlowSafety: pass case 2") {
    auto result = runCheckTest("LintW467CaseAndControlFlowSafety", R"(
module top ;
    logic [1:0] sel;
    logic y;
    always_comb begin
        if (sel == 2'b10)
            y = 1'b1;
        else
            y = 1'b0;
    end
endmodule
)");
    CHECK(result);
}
