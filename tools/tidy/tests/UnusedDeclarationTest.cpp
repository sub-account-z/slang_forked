// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("UnusedDeclaration: violation case 1") {
    auto result = runCheckTest("UnusedDeclaration", R"(
module top ;
    logic unused_sig;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("UnusedDeclaration: violation case 2") {
    auto result = runCheckTest("UnusedDeclaration", R"(
module top ;
    logic y;
    logic [4:0] net; assign y = net[2:0]; // upper bits unused
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("UnusedDeclaration: violation case 3") {
    auto result = runCheckTest("UnusedDeclaration", R"(
module top ;
    logic a;
    logic y;
    int tmp; always_comb y = a;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("UnusedDeclaration: pass case 1") {
    auto result = runCheckTest("UnusedDeclaration", R"(
module top ;
    logic used_sig;
    initial $display("%0d", used_sig);
endmodule
)");
    CHECK(result);
}

TEST_CASE("UnusedDeclaration: pass case 2") {
    auto result = runCheckTest("UnusedDeclaration", R"(
module top ;
    logic [4:0] net;
    initial $display("%0d", ^net);
endmodule
)");
    CHECK(result);
}

TEST_CASE("UnusedDeclaration: pass case 3") {
    auto result = runCheckTest("UnusedDeclaration", R"(
module top ;
    logic [31:0] registers [1:31];
    logic [4:0] rs1_addr;
    initial begin
        rs1_addr = 5'd1;
        $display("%0d", registers[rs1_addr]);
    end
endmodule
)");
    CHECK(result);
}
