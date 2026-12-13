// 这个测试回答：同样两项检查，用 GoogleTest 写是什么样子？
#include "shape/area.h"
#include <gtest/gtest.h>

// 这里不写 main。链接的 GTest::gtest_main 已经提供了一个。
TEST(Area, Rectangle) {
    EXPECT_EQ(12, shape::area(3, 4));
}

TEST(Area, ZeroWidth) {
    EXPECT_EQ(0, shape::area(0, 4));
}
