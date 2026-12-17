#include <gtest/gtest.h>
#include "geo.h"

TEST(Haversine, SamePointIsZero) { EXPECT_DOUBLE_EQ(haversine_m(52.5, 13.4, 52.5, 13.4), 0.0); }

TEST(Haversine, OneDegreeLatitude) { EXPECT_NEAR(haversine_m(0, 0, 1, 0), 111195.0, 1.0); }
