// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("UnConstrLoop: violation case 1") {
    auto result = runCheckTest("UnConstrLoop", R"(
module m(input logic a, output logic y);
    always_comb begin
        while (a)
            y = 1'b1;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("UnConstrLoop: violation case 2") {
    auto result = runCheckTest("UnConstrLoop", R"(
module top ;
    logic a;
    logic tmp;
    initial forever tmp = a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("UnConstrLoop: violation case 3") {
    auto result = runCheckTest("UnConstrLoop", R"(
module top;
    logic clk;
    logic q;
    always @(posedge clk) begin
        while (1'b1)
            q <= 1'b0;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("UnConstrLoop: pass case 1") {
    auto result = runCheckTest("UnConstrLoop", R"(
module m(input logic a, output logic y); always_comb begin y = '0; if (a) y = 1'b1; end endmodule
)");
    CHECK(result);
}

TEST_CASE("UnConstrLoop: pass case 2") {
    auto result = runCheckTest("UnConstrLoop", R"(
module top;
    logic [1:0] y;
    always_comb begin
        y = '0;
        for (int i = 0; i < 2; i++)
            y[i] = 1'b1;
    end
endmodule
)");
    CHECK(result);
}
