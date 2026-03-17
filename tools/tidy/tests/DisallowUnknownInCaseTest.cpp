// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("DisallowUnknownInCase: pass case 1") {
    auto result = runCheckTest("DisallowUnknownInCase", R"(
module top ;
    logic [3:0] y;
    logic [1:0] a;
    logic       en;

    always_comb begin
      y = '0;
      case ({en,a})
        3'b100: y[a] = 1'b1;
        3'b101: y[a] = 1'b1;
        3'b110: y[a] = 1'b1;
        3'b111: y[a] = 1'b1;
      endcase
    	end
endmodule
)");
    CHECK(result);
}

TEST_CASE("DisallowUnknownInCase: violation case 1") {
    auto result = runCheckTest("DisallowUnknownInCase", R"(
module top ;
    logic [3:0] y;
    logic [1:0] a;
    logic       en;

    always_comb begin
      y = '0;
      priority case ({en,a})
        3'b100: y[a] = 1'b1;
        3'b10x: y[a] = 1'b1;
        3'b110: y[a] = 1'b1;
        3'b111: y[a] = 1'b1;
      endcase
    	end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("DisallowUnknownInCase: pass case 2") {
    auto result = runCheckTest("DisallowUnknownInCase", R"(
module top ;
    logic b;
    logic q;
    always @(*)
      begin
        priority case (tmpSig) inside
            3'b00? : q<=1;
            3'b0?0 : q<=2;
            3'b?00 : q<=3;
    endcase

    end
endmodule
)");
    CHECK(result);
}

TEST_CASE("DisallowUnknownInCase: pass case 3") {
    auto result = runCheckTest("DisallowUnknownInCase", R"(
module top ;
    logic a;
    logic en;
    logic y;
    always_comb begin
      y = '0;
     case ({en,a})
        3'b10z: y[a] = 1'b1;
        3'b110: y[a] = 1'b1;
        3'b111: y[a] = 1'b1;
      endcase
    end
endmodule
)");
    CHECK(result);
}
