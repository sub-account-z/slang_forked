// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW499StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW499StructuralGuideline", R"(
module top(input logic sel, output logic [7:0] y);
    function automatic logic [7:0] build_byte(input logic choose);
        begin
            build_byte[3:0] = choose ? 4'hF : 4'h0;
        end
    endfunction

    assign y = build_byte(sel);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW499StructuralGuideline: violation case 2") {
    auto result = runCheckTest("LintW499StructuralGuideline", R"(
module top(input logic sel, output logic [7:0] y);
    function automatic logic [7:0] build_byte(input logic choose);
        begin
            if (choose)
                build_byte[3:0] = 4'hA;
            else
                build_byte[7:4] = 4'h5;
        end
    endfunction

    assign y = build_byte(sel);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW499StructuralGuideline: violation case 3") {
        auto result = runCheckTest("LintW499StructuralGuideline", R"(
module top(input logic [1:0] sel, output logic [7:0] y);
    function automatic logic [7:0] build_byte(input logic [1:0] choose);
        begin
            case (choose)
                2'd0: build_byte = 8'h00;
                2'd1: build_byte = 8'h11;
            endcase
        end
    endfunction

    assign y = build_byte(sel);
endmodule
)");
        CHECK_FALSE(result);
}

TEST_CASE("LintW499StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW499StructuralGuideline", R"(
module top(input logic sel, output logic [7:0] y);
    function automatic logic [7:0] build_byte(input logic choose);
        begin
            if (choose)
                build_byte = 8'hFF;
            else
                build_byte = 8'h00;
        end
    endfunction

    assign y = build_byte(sel);
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW499StructuralGuideline: pass case 2") {
    auto result = runCheckTest("LintW499StructuralGuideline", R"(
module top(input logic sel, output logic [7:0] y);
    function automatic logic [7:0] build_byte(input logic choose);
        begin
            build_byte[3:0] = choose ? 4'hA : 4'h5;
            build_byte[7:4] = choose ? 4'h5 : 4'hA;
        end
    endfunction

    assign y = build_byte(sel);
endmodule
)");
    CHECK(result);
}

TEST_CASE("LintW499StructuralGuideline: pass case 3") {
        auto result = runCheckTest("LintW499StructuralGuideline", R"(
module top(input logic [1:0] sel, output logic [7:0] y);
    function automatic logic [7:0] build_byte(input logic [1:0] choose);
        begin
            case (choose)
                2'd0: build_byte = 8'h00;
                2'd1: build_byte = 8'h11;
                default: build_byte = 8'hFF;
            endcase
        end
    endfunction

    assign y = build_byte(sel);
endmodule
)");
        CHECK(result);
}

TEST_CASE("LintW499StructuralGuideline: pass case 4") {
    auto result = runCheckTest("LintW499StructuralGuideline", R"(
module top(input logic sel, output logic [7:0] y);
    function automatic logic [7:0] build_byte(input logic choose);
        begin
            if (choose)
                return 8'hA5;
            else
                return 8'h5A;
        end
    endfunction

    assign y = build_byte(sel);
endmodule
)");
    CHECK(result);
}
