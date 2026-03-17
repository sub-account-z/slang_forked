// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("Infiniteloop: violation case 1") {
    auto result = runCheckTest("Infiniteloop", R"(
module top;
    logic a;
    always_comb begin
        forever begin
            a = 1'b1;
        end
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("Infiniteloop: pass case 1") {
    auto result = runCheckTest("Infiniteloop", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("Infiniteloop: pass case 2") {
    auto result = runCheckTest("Infiniteloop", R"(
module top;
    logic [1:0] i;
    always_comb begin
        while (1'b1) begin
            i = i + 1'b1;
            break;
        end
    end
endmodule
)");
    CHECK(result);
}
