#include "domain.h"

#include <gtest/gtest.h>

TEST(DomainContract, Size) {
  EXPECT_EQ(0, (pp1::Domain<0>::Size()));
  EXPECT_EQ(1, (pp1::Domain<1>::Size()));
  EXPECT_EQ(2, (pp1::Domain<2>::Size()));
  EXPECT_EQ(2, (pp1::Domain<1, 2>::Size()));
  EXPECT_EQ(24, (pp1::Domain<2, 3, 4>::Size()));
  EXPECT_EQ(120, (pp1::Domain<2, 3, 4, 5>::Size()));
}

TEST(DomainContract, Rank) {
  EXPECT_EQ(1, (pp1::Domain<0>::Rank()));
  EXPECT_EQ(1, (pp1::Domain<1>::Rank()));
  EXPECT_EQ(1, (pp1::Domain<2>::Rank()));
  EXPECT_EQ(2, (pp1::Domain<1, 2>::Rank()));
  EXPECT_EQ(3, (pp1::Domain<2, 3, 4>::Rank()));
  EXPECT_EQ(4, (pp1::Domain<2, 3, 4, 5>::Rank()));
}

TEST(DomainContract, SizeAxis) {
  EXPECT_EQ(0, (pp1::Domain<0>::Size(0)));
  EXPECT_EQ(1, (pp1::Domain<1>::Size(0)));
  EXPECT_EQ(2, (pp1::Domain<2>::Size(0)));
  EXPECT_EQ(2, (pp1::Domain<1, 2>::Size(1)));
  EXPECT_EQ(3, (pp1::Domain<2, 3, 4>::Size(1)));
  EXPECT_EQ(4, (pp1::Domain<2, 3, 4, 5>::Size(2)));
}

TEST(DomainContract, Last) {
  EXPECT_EQ(0, (pp1::Domain<0>::Last()));
  EXPECT_EQ(1, (pp1::Domain<1>::Last()));
  EXPECT_EQ(2, (pp1::Domain<2>::Last()));
  EXPECT_EQ(2, (pp1::Domain<1, 2>::Last()));
  EXPECT_EQ(4, (pp1::Domain<2, 3, 4>::Last()));
  EXPECT_EQ(5, (pp1::Domain<2, 3, 4, 5>::Last()));
}

TEST(DomainContract, ToString) {
  EXPECT_EQ("Domain [0]", (pp1::Domain<0>::ToString()));
  EXPECT_EQ("Domain [1]", (pp1::Domain<1>::ToString()));
  EXPECT_EQ("Domain [2]", (pp1::Domain<2>::ToString()));
  EXPECT_EQ("Domain [1, 2]", (pp1::Domain<1, 2>::ToString()));
  EXPECT_EQ("Domain [2, 3, 4]", (pp1::Domain<2, 3, 4>::ToString()));
  EXPECT_EQ("Domain [2, 3, 4, 5]", (pp1::Domain<2, 3, 4, 5>::ToString()));
}

TEST(DomainContract, Strides) {
  EXPECT_EQ((std::array<size_t, 1>{1}), (pp1::Domain<0>::Strides()));
  EXPECT_EQ((std::array<size_t, 1>{1}), (pp1::Domain<1>::Strides()));
  EXPECT_EQ((std::array<size_t, 1>{1}), (pp1::Domain<2>::Strides()));
  EXPECT_EQ((std::array<size_t, 2>{2, 1}), (pp1::Domain<1, 2>::Strides()));
  EXPECT_EQ((std::array<size_t, 3>{12, 4, 1}),
            (pp1::Domain<2, 3, 4>::Strides()));
  EXPECT_EQ((std::array<size_t, 4>{60, 20, 5, 1}),
            (pp1::Domain<2, 3, 4, 5>::Strides()));
}
