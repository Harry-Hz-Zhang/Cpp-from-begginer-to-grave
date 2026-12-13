#include "lesson/distance.h"
#include <gtest/gtest.h>

// 第一个名字表示被测功能，第二个名字表示这次要检查的行为。
TEST(Distance, SamePoint) {
    EXPECT_EQ(0, lesson::squared_distance(7, 7));
}

TEST(Distance, ReverseOrder) {
    EXPECT_EQ(25, lesson::squared_distance(7, 2));
}
