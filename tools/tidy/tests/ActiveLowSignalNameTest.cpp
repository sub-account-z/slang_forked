// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ActiveLowSignalName: violation case 1") {
    auto result = runCheckTest("ActiveLowSignalName", R"(
module top ;
    logic b;
    always @(test_high)
      if(test_high == 1'b0)
        b <= 1'b1;
      else
        b <= 1'b0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ActiveLowSignalName: violation case 2") {
    auto result = runCheckTest("ActiveLowSignalName", R"(
module top (
    input logic clock
);
    logic q;
    always @(posedge clock or negedge test_high)
      if(test_high == 1'b0)
        q <= 1'b0;
      else
        q <= in;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ActiveLowSignalName: violation case 3") {
    auto result = runCheckTest("ActiveLowSignalName", R"(
module top (
    input logic clock
);
    logic b;
    logic [7:0] data;
    logic q;
    always @(posedge clock or negedge test_high)
      if(test_high == 1'b1)
        q <= data;
      else
    b <= 1'b1;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ActiveLowSignalName: violation case 4") {
    auto result = runCheckTest("ActiveLowSignalName", R"(
module top ;
    logic b;
    logic [7:0] data;
    logic enable;
    always @(enable or data)
      if (!enable) b <= data;
      else b <= 1'bZ;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ActiveLowSignalName: violation case 5") {
    auto result = runCheckTest("ActiveLowSignalName", R"(
module top ;
    logic b;
    logic [7:0] data;
    always @(posedge clk_sys or negedge rst_sys_n)
      begin
        if(test_high == 1'b0)
          b1 <= 1'b1;
        else
          b1 <= data;
        if ( !rst_sys_n )
          begin
            b <= 1'b0 ;
            test_high <= 1'b0 ;
          end
      end
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ActiveLowSignalName: pass case 1") {
    auto result = runCheckTest("ActiveLowSignalName", R"(
module top ;
    logic clk_i;
endmodule
)");
    CHECK(result);
}

TEST_CASE("ActiveLowSignalName: pass case 2") {
    auto result = runCheckTest("ActiveLowSignalName", R"(
module top ;
    logic rst_ni;
endmodule
)");
    CHECK(result);
}
