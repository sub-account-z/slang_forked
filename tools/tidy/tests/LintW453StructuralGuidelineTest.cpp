// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("LintW453StructuralGuideline: violation case 1") {
    auto result = runCheckTest("LintW453StructuralGuideline", R"(
module top;
  logic [7:0] sel;
  logic [7:0] y;
  always_comb begin
    case (sel)
      8'd0: y = 8'd0;
      8'd1: y = 8'd1;
      8'd2: y = 8'd2;
      8'd3: y = 8'd3;
      8'd4: y = 8'd4;
      8'd5: y = 8'd5;
      8'd6: y = 8'd6;
      8'd7: y = 8'd7;
      8'd8: y = 8'd8;
      8'd9: y = 8'd9;
      8'd10: y = 8'd10;
      8'd11: y = 8'd11;
      8'd12: y = 8'd12;
      8'd13: y = 8'd13;
      8'd14: y = 8'd14;
      8'd15: y = 8'd15;
      8'd16: y = 8'd16;
      8'd17: y = 8'd17;
      8'd18: y = 8'd18;
      8'd19: y = 8'd19;
      8'd20: y = 8'd20;
      8'd21: y = 8'd21;
      8'd22: y = 8'd22;
      8'd23: y = 8'd23;
      8'd24: y = 8'd24;
      8'd25: y = 8'd25;
      8'd26: y = 8'd26;
      8'd27: y = 8'd27;
      8'd28: y = 8'd28;
      8'd29: y = 8'd29;
      8'd30: y = 8'd30;
      8'd31: y = 8'd31;
      8'd32: y = 8'd32;
      8'd33: y = 8'd33;
      8'd34: y = 8'd34;
      8'd35: y = 8'd35;
      8'd36: y = 8'd36;
      8'd37: y = 8'd37;
      8'd38: y = 8'd38;
      8'd39: y = 8'd39;
      8'd40: y = 8'd40;
      8'd41: y = 8'd41;
      8'd42: y = 8'd42;
      8'd43: y = 8'd43;
      8'd44: y = 8'd44;
      8'd45: y = 8'd45;
      8'd46: y = 8'd46;
      8'd47: y = 8'd47;
      8'd48: y = 8'd48;
      8'd49: y = 8'd49;
      8'd50: y = 8'd50;
      8'd51: y = 8'd51;
      8'd52: y = 8'd52;
      8'd53: y = 8'd53;
      8'd54: y = 8'd54;
      8'd55: y = 8'd55;
      8'd56: y = 8'd56;
      8'd57: y = 8'd57;
      8'd58: y = 8'd58;
      8'd59: y = 8'd59;
      8'd60: y = 8'd60;
      8'd61: y = 8'd61;
      8'd62: y = 8'd62;
      8'd63: y = 8'd63;
      default: y = 8'd0;
    endcase
  end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("LintW453StructuralGuideline: pass case 1") {
    auto result = runCheckTest("LintW453StructuralGuideline", R"(
module top;
  logic [1:0] sel;
  logic y;
  always_comb begin
    case (sel)
      2'b00: y = 1'b0;
      2'b01: y = 1'b1;
      default: y = 1'b0;
    endcase
  end
endmodule
)");
    CHECK(result);
}
