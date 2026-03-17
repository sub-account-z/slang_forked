// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("SignedUnsignedExpression: pass case 1") {
    auto result = runCheckTest("SignedUnsignedExpression", R"(
module top ;
    reg signed [3:0] a;
    reg [7:0] out;
    assign out = a <<< 2;
endmodule
)");
    CHECK(result);
}

TEST_CASE("SignedUnsignedExpression: violation case 2") {
    auto result = runCheckTest("SignedUnsignedExpression", R"(
module top ;
    reg signed [3:0] a;
    reg [7:0] out;
    assign out = a << 4;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SignedUnsignedExpression: pass case 2") {
    auto result = runCheckTest("SignedUnsignedExpression", R"(
module top ;
    reg signed [3:0] a;
    reg [3:0] b;
    reg [3:0] c;
    reg [7:0] out;
    assign out = (a+(b-c)) << 6;
endmodule
)");
    CHECK(result);
}

TEST_CASE("SignedUnsignedExpression: pass case 3") {
    auto result = runCheckTest("SignedUnsignedExpression", R"(
module top ;
    reg signed [3:0] d;
    reg [3:0] b, c, a;
    reg [7:0] out;
    assign out = ((a + b)+c - d) >> 4;
endmodule
)");
    CHECK(result);
}

TEST_CASE("SignedUnsignedExpression: pass case 4") {
    auto result = runCheckTest("SignedUnsignedExpression", R"(
module top ;
    reg signed [3:0] a;
    reg [3:0] b, c;
    reg [7:0] out;
    assign out = (c - b) >> a;
endmodule
)");
    CHECK(result);
}

TEST_CASE("SignedUnsignedExpression: violation case 6") {
    auto result = runCheckTest("SignedUnsignedExpression", R"(
module top ;
    reg signed a;
    reg c;
    reg [7:0] out;
    assign out = $signed(c) >> 2;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SignedUnsignedExpression: violation case 7") {
    auto result = runCheckTest("SignedUnsignedExpression", R"(
module top ;
    reg [3:0] a;
    reg [7:0] out;
    assign out = a <<< 4;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SignedUnsignedExpression: violation case 8") {
    auto result = runCheckTest("SignedUnsignedExpression", R"(
module top ;
    reg signed [3:0] a;
    reg signed [3:0] b;
    reg [3:0] c;
    reg [7:0] out;
    assign out = (a+(b-c)) <<< 6;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SignedUnsignedExpression: violation case 9") {
    auto result = runCheckTest("SignedUnsignedExpression", R"(
module top ;
    reg signed [3:0] a, b, c;
    reg [3:0] d;
    reg [7:0] out;
    assign out = ((a + b)+c-(d))>>>4;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SignedUnsignedExpression: pass case 5") {
    auto result = runCheckTest("SignedUnsignedExpression", R"(
module top ;
    reg [3:0] a;
    reg signed [3:0] b, c;
    reg [7:0] out;
    assign out = (c - b) <<< a;
endmodule
)");
    CHECK(result);
}

TEST_CASE("SignedUnsignedExpression: violation case 11") {
    auto result = runCheckTest("SignedUnsignedExpression", R"(
module top ;
    reg signed a;
    reg c;
    reg [7:0] out;
    assign out = $unsigned(a) >>> 3;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("SignedUnsignedExpression: pass case 6") {
    auto result = runCheckTest("SignedUnsignedExpression", R"(
module top ;
    logic y;
    logic signed [7:0] a, b; assign y = a + b;
endmodule
)");
    CHECK(result);
}

TEST_CASE("SignedUnsignedExpression: pass case 7") {
    auto result = runCheckTest("SignedUnsignedExpression", R"(
module top ;
    logic y;
    logic [7:0] a; assign y = a << 1;
endmodule
)");
    CHECK(result);
}

TEST_CASE("SignedUnsignedExpression: pass case 8") {
    auto result = runCheckTest("SignedUnsignedExpression", R"(
module top ;
    logic [31:0] a;
    logic [4:0] shamt;
    logic [31:0] out;
    assign out = $unsigned($signed(a) >>> shamt);
endmodule
)");
    CHECK(result);
}
