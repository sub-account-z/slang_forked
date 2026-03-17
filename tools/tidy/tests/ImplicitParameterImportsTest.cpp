// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ImplicitParameterImports: pass case 1") {
    auto result = runCheckTest("ImplicitParameterImports", R"(
package test_p;
    localparam int pkg_param = 2;
endpackage

module test(input logic i, output logic o);
    import test_p::*;
    localparam int my_param = 1;
    assign o = i ? pkg_param : my_param;
endmodule
)");
    CHECK(result);
}

TEST_CASE("ImplicitParameterImports: violation case 1") {
    auto result = runCheckTest("ImplicitParameterImports", R"(
package test_p;
    localparam int my_param = 2;
endpackage

module test(input logic i, output logic o);
    import test_p::*;
    localparam int my_param = 1;
    assign o = i ? my_param : 1'b0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ImplicitParameterImports: violation case 2") {
    auto result = runCheckTest("ImplicitParameterImports", R"(
package test_p;
    localparam int my_param = 2;
endpackage

localparam int my_param = 1;

module test(input logic i, output logic o);
    import test_p::*;
    assign o = i ? my_param[0] : 1'b0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ImplicitParameterImports: violation case 3") {
    auto result = runCheckTest("ImplicitParameterImports", R"(
package test_p;
    localparam int my_param = 2;
endpackage

task automatic convert(input logic [7:0] temp_in, output logic temp_out);
    import test_p::*;
    localparam int my_param = 1;
    temp_out = temp_in[0] ^ my_param[0];
endtask

module test(input logic [7:0] i, output logic o);
    always_comb convert(i, o);
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ImplicitParameterImports: violation case 4") {
    auto result = runCheckTest("ImplicitParameterImports", R"(
package test_p;
    localparam int my_param = 2;
endpackage

import test_p::*;

module test(input logic i, output logic o);
    localparam int my_param = 1;
    assign o = i ? my_param[0] : 1'b0;
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ImplicitParameterImports: pass case 2") {
    auto result = runCheckTest("ImplicitParameterImports", R"(
package test_p;
    localparam int my_param = 2;
endpackage

module test(input logic i, output logic o);
    import test_p::*;
    localparam int other_param = 1;
    assign o = i ? my_param : other_param;
endmodule
)");
    CHECK(result);
}

TEST_CASE("ImplicitParameterImports: pass case 3") {
    auto result = runCheckTest("ImplicitParameterImports", R"(
package test_p;
    localparam int my_param = 2;
    localparam int new_param = 3;
endpackage

module test(input logic i, output logic o);
    import test_p::new_param;
    localparam int my_param = 1;
    assign o = i ? new_param[0] : my_param[0];
endmodule
)");
    CHECK(result);
}

TEST_CASE("ImplicitParameterImports: pass case 4") {
    auto result = runCheckTest("ImplicitParameterImports", R"(
package test_p;
    localparam int other_param = 2;
endpackage

module test(input logic i, output logic o);
    import test_p::*;
    localparam int my_param = 1;
    assign o = i ? my_param : other_param;
endmodule
)");
    CHECK(result);
}
