// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "Test.h"
#include "TidyFactory.h"
#include "TidyTest.h"

TEST_CASE("ImproperRangeIndex: violation case 1") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [8:0] data;
    logic [2:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK(result);
}

TEST_CASE("ImproperRangeIndex: violation case 2") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [8:0] data;
    logic [5:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ImproperRangeIndex: violation case 3") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [4:0] data;
    logic [1:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK(result);
}

TEST_CASE("ImproperRangeIndex: violation case 4") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [4:0] data;
    logic [3:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ImproperRangeIndex: violation case 5") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [5:0] data;
    logic [1:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK(result);
}

TEST_CASE("ImproperRangeIndex: violation case 6") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [9:0] data;
    logic [2:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK(result);
}

TEST_CASE("ImproperRangeIndex: violation case 7") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [9:0] data;
    logic [4:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ImproperRangeIndex: violation case 8") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [15:0] data;
    logic [2:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK(result);
}

TEST_CASE("ImproperRangeIndex: violation case 9") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [15:0] data;
    logic [5:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ImproperRangeIndex: violation case 10") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [2:0] data;
    logic idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK(result);
}

TEST_CASE("ImproperRangeIndex: violation case 11") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [2:0] data;
    logic [3:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ImproperRangeIndex: violation case 12") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [11:0] data;
    logic [2:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK(result);
}

TEST_CASE("ImproperRangeIndex: violation case 13") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [11:0] data;
    logic [4:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ImproperRangeIndex: violation case 14") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [32:0] data;
    logic [4:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK(result);
}

TEST_CASE("ImproperRangeIndex: violation case 15") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [32:0] data;
    logic [6:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ImproperRangeIndex: violation case 16") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [6:0] data;
    logic [3:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ImproperRangeIndex: violation case 17") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [1:0] data;
    logic [1:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK_FALSE(result);
}

TEST_CASE("ImproperRangeIndex: pass case 1") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top;
    logic [7:0] data;
    logic [2:0] idx;
    logic out;
    assign out = data[idx];
endmodule
)");
    CHECK(result);
}

TEST_CASE("ImproperRangeIndex: pass case 2") {
    auto result = runCheckTest("ImproperRangeIndex", R"(
module top ;
    logic [7:0] data;
    logic y;
    assign y = data[3:0];
endmodule
)");
    CHECK(result);
}
