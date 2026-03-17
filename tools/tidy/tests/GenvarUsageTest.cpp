// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("GenvarUsage: violation case 1") {
    auto result = runCheckTest("GenvarUsage", R"(
module top ;
    wire [5:0] a;
    wire [5:0] b;
    genvar i;
    genvar j; // declared but not used
    generate
      for (i=0; i<3;i=i+1) begin : gi
      assign a[i] = b[i];
      end
    endgenerate
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("GenvarUsage: violation case 2") {
    auto result = runCheckTest("GenvarUsage", R"(
module top;
    genvar i;
    logic y;
    assign y = 1'b0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("GenvarUsage: pass case 1") {
    auto result = runCheckTest("GenvarUsage", R"(
module top ;
    genvar i;
    logic [2:0] a;
    logic [2:0] b;
    generate
      for (i = 0; i < 3; i = i + 1) begin : gi
        assign a[i] = b[i];
      end
    endgenerate
endmodule
)");
    CHECK(result);
}

TEST_CASE("GenvarUsage: pass case 2") {
    auto result = runCheckTest("GenvarUsage", R"(
module top ;
    logic y;
    assign y = 1'b0;
endmodule
)");
    CHECK(result);
}
