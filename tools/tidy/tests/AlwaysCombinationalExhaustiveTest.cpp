// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("AlwaysCombinationalExhaustive: violation case 1") {
    auto result = runCheckTest("AlwaysCombinationalExhaustive", R"(
module top;
    logic a;
    logic sel;
    logic y;
    always_comb begin
        if (sel)
            y = a;
    end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("AlwaysCombinationalExhaustive: pass case 1") {
    auto result = runCheckTest("AlwaysCombinationalExhaustive", R"(
module top;
    logic a;
    logic sel;
    logic y;
    always_comb begin
        if (sel)
            y = a;
        else
            y = '0;
    end
endmodule
)");
    CHECK(result);
}

TEST_CASE("AlwaysCombinationalExhaustive: pass case 2") {
    auto result = runCheckTest("AlwaysCombinationalExhaustive", R"(
module top;
    logic a;
    logic b;
    logic sel;
    logic y;
    always_comb unique case (sel)
        1'b0: y = a;
        1'b1: y = b;
        default: y = '0;
    endcase
endmodule
)");
    CHECK(result);
}

TEST_CASE("AlwaysCombinationalExhaustive: pass case 3") {
    auto result = runCheckTest("AlwaysCombinationalExhaustive", R"(
module top;
    logic sel;
    logic [1:0] y;
    always_comb begin
        y = 2'b00;
        if (sel)
            y = 2'b01;
    end
endmodule
)");
    CHECK(result);
}

TEST_CASE("AlwaysCombinationalExhaustive: pass case 4") {
    auto result = runCheckTest("AlwaysCombinationalExhaustive", R"(
module top;
    logic [1:0] sel;
    logic [1:0] y;
    always_comb begin
        y = 2'b00;
        if (sel[1])
            y = 2'b01;
        else if (sel[0])
            y = 2'b10;
    end
endmodule
)");
    CHECK(result);
}

TEST_CASE("AlwaysCombinationalExhaustive: violation case 2") {
    auto result = runCheckTest("AlwaysCombinationalExhaustive", R"(
module top;
    logic sel;
    logic a;
    logic b;
    always_comb begin
        a = 1'b0;
        if (sel) begin
            a = 1'b1;
            b = 1'b1;
        end
    end
endmodule
)");
    CHECK_FALSE(result);
}
