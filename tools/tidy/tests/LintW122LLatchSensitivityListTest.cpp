// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW122LLatchSensitivityList: violation case 1") {
    auto result = runCheckTest("LintW122LLatchSensitivityList", R"SV(
module top (enable, data, aux, out);
    input enable, data, aux;
    output out;

    reg q;

    always @(enable or data)
        begin
            if (enable)
                q <= aux;
        end

    assign out = q;
endmodule
)SV");
    CHECK_FALSE(result);
}

TEST_CASE("LintW122LLatchSensitivityList: violation case 2") {
    auto result = runCheckTest("LintW122LLatchSensitivityList", R"SV(
module top (enable, data, out);
  input enable, data;
  output out;

  reg q;

  always @(enable)
    begin
      if (enable)
        q <= data;
    end

  assign out = q;
endmodule
)SV");
    CHECK_FALSE(result);
}

TEST_CASE("LintW122LLatchSensitivityList: violation case 3") {
    auto result = runCheckTest("LintW122LLatchSensitivityList", R"SV(
module top (enable, sel, a, b, out);
    input enable, sel;
    input [7:0] a, b;
    output [7:0] out;

    reg [7:0] q;

    always @(enable or sel)
        begin
            if (enable)
                q <= sel ? a : b;
        end

    assign out = q;
endmodule
)SV");
    CHECK_FALSE(result);
}

TEST_CASE("LintW122LLatchSensitivityList: pass case 1") {
    auto result = runCheckTest("LintW122LLatchSensitivityList", R"SV(
module top (enable, data, aux, out);
    input enable, data, aux;
    output out;

    reg q;

    always @(enable or data or aux)
        begin
            if (enable)
                q <= aux;
        end

    assign out = q;
endmodule
)SV");
    CHECK(result);
}

TEST_CASE("LintW122LLatchSensitivityList: pass case 2") {
    auto result = runCheckTest("LintW122LLatchSensitivityList", R"SV(
module top;
    logic clk, d, q;
    always @(posedge clk) begin
      q <= d;
    end
endmodule
)SV");
    CHECK(result);
}
