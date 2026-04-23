#include <gtest/gtest.h>
#include "../src/calculator.h"

class CalcTest : public ::testing::Test {
protected:
    Calculator c;
};

TEST_F(CalcTest, Add) {
    EXPECT_EQ(c.add(2, 3), 5);
    EXPECT_EQ(c.add(-1, 1), 0);
    EXPECT_EQ(c.add(0, 0), 0);
}

TEST_F(CalcTest, Sub) {
    EXPECT_EQ(c.sub(10, 3), 7);
    EXPECT_EQ(c.sub(0, 5), -5);
}

TEST_F(CalcTest, Mul) {
    EXPECT_EQ(c.mul(4, 5), 20);
    EXPECT_EQ(c.mul(-2, 3), -6);
}

TEST_F(CalcTest, Div) {
    EXPECT_DOUBLE_EQ(c.div(10.0, 4.0), 2.5);
    EXPECT_DOUBLE_EQ(c.div(9.0, 3.0), 3.0);
}

TEST_F(CalcTest, DivByZero) {
    EXPECT_THROW(c.div(1.0, 0.0), std::invalid_argument);
}

// 参数化测试
struct AddParam { int a, b, expected; };
class AddParamTest : public ::testing::TestWithParam<AddParam> {};

TEST_P(AddParamTest, Check) {
    Calculator calc;
    EXPECT_EQ(calc.add(GetParam().a, GetParam().b), GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(AddCases, AddParamTest, ::testing::Values(
    AddParam{1, 2, 3},
    AddParam{-1, -1, -2},
    AddParam{100, -100, 0},
    AddParam{0, 0, 0}
));
