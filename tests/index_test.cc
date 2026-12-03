#include "index.h"

#include <gtest/gtest.h>

TEST(Indices, Contracts) {
  EXPECT_EQ((std::array<size_t, 0>{}), (pp1::Indices<>::AsArr()));

  EXPECT_EQ((std::array<size_t, 1>{0}), (pp1::Indices<0>::AsArr()));

  EXPECT_EQ((std::array<size_t, 1>{1}), (pp1::Indices<1>::AsArr()));

  EXPECT_EQ((std::array<size_t, 3>{3, 2, 3}), (pp1::Indices<3, 2, 3>::AsArr()));
}

TEST(SigIndices, SpecifyingDim) {
  using sig_indice = pp1::SigIndices<-1, -2, -3, 0, 3, 2, 1>;

  EXPECT_EQ((std::array<size_t, 7>{3, 2, 1, 0, 3, 2, 1}),
            (sig_indice::ToIndices<4>().AsArr()));
  EXPECT_EQ((std::array<size_t, 7>{4, 3, 2, 0, 3, 2, 1}),
            (sig_indice::ToIndices<5>().AsArr()));
  EXPECT_EQ((std::array<size_t, 7>{5, 4, 3, 0, 3, 2, 1}),
            (sig_indice::ToIndices<6>().AsArr()));
  EXPECT_EQ((std::array<size_t, 7>{6, 5, 4, 0, 3, 2, 1}),
            (sig_indice::ToIndices<7>().AsArr()));
  EXPECT_EQ((std::array<size_t, 7>{7, 6, 5, 0, 3, 2, 1}),
            (sig_indice::ToIndices<8>().AsArr()));
  EXPECT_EQ((std::array<size_t, 7>{8, 7, 6, 0, 3, 2, 1}),
            (sig_indice::ToIndices<9>().AsArr()));
}

TEST(SliceTest, Empty) {
  static_assert(std::is_same_v<pp1::Indices<0, 1, 2, 3, 4, 5, 6, 7, 8, 9>,
                               decltype(pp1::Slice<"">::ToIndices<10>())>);
  static_assert(std::is_same_v<pp1::Indices<0, 1, 2, 3, 4, 5, 6, 7, 8, 9>,
                               decltype(pp1::Slice<"  ">::ToIndices<10>())>);

  static_assert(std::is_same_v<pp1::Indices<0, 1, 2, 3, 4, 5, 6, 7, 8, 9>,
                               decltype(pp1::Slice<":  ">::ToIndices<10>())>);
  static_assert(std::is_same_v<pp1::Indices<0, 1, 2, 3, 4, 5, 6, 7, 8, 9>,
                               decltype(pp1::Slice<"::  ">::ToIndices<10>())>);
}

TEST(SliceTest, SpecifyingStartAscending) {
  static_assert(std::is_same_v<pp1::Indices<1, 2, 3, 4, 5, 6, 7, 8, 9>,
                               decltype(pp1::Slice<"1">::ToIndices<10>())>);
  static_assert(std::is_same_v<pp1::Indices<6, 7, 8, 9>,
                               decltype(pp1::Slice<"6:">::ToIndices<10>())>);
  static_assert(std::is_same_v<pp1::Indices<9>,
                               decltype(pp1::Slice<"9::">::ToIndices<10>())>);
  static_assert(std::is_same_v<pp1::Indices<>,
                               decltype(pp1::Slice<"10">::ToIndices<10>())>);
}

TEST(SliceTest, SpecifyingStartStopAscending) {
  static_assert(std::is_same_v<pp1::Indices<2, 3, 4, 5, 6, 7>,
                               decltype(pp1::Slice<"2:8">::ToIndices<10>())>);
  static_assert(std::is_same_v<pp1::Indices<3, 4, 5, 6, 7, 8>,
                               decltype(pp1::Slice<"3:9:">::ToIndices<10>())>);
  static_assert(
      std::is_same_v<pp1::Indices<9>,
                     decltype(pp1::Slice<" 9: 12  ">::ToIndices<10>())>);
  static_assert(std::is_same_v<pp1::Indices<2, 3, 4, 5, 6, 7, 8, 9>,
                               decltype(pp1::Slice<"2:12:">::ToIndices<10>())>);
}

TEST(SliceTest, DescendingOnly) {
  static_assert(std::is_same_v<pp1::Indices<9, 8, 7, 6, 5, 4, 3, 2, 1, 0>,
                               decltype(pp1::Slice<": :-1">::ToIndices<10>())>);
  static_assert(std::is_same_v<pp1::Indices<9, 7, 5, 3, 1>,
                               decltype(pp1::Slice<"::-2">::ToIndices<10>())>);
  static_assert(std::is_same_v<pp1::Indices<9, 6, 3, 0>,
                               decltype(pp1::Slice<": :-3">::ToIndices<10>())>);
  static_assert(std::is_same_v<pp1::Indices<9, 3>,
                               decltype(pp1::Slice<"::-6">::ToIndices<10>())>);
  static_assert(std::is_same_v<pp1::Indices<9>,
                               decltype(pp1::Slice<"::-10">::ToIndices<10>())>);
}

TEST(SliceTest, MisingPosNegIndex) {
  static_assert(
      std::is_same_v<pp1::Indices<>,
                     decltype(pp1::Slice<"2:8:-1">::ToIndices<10>())>);
  static_assert(std::is_same_v<pp1::Indices<2, 4, 6>,
                               decltype(pp1::Slice<"2:8:2">::ToIndices<10>())>);
  static_assert(
      std::is_same_v<pp1::Indices<2, 4, 6>,
                     decltype(pp1::Slice<"-8:8:2">::ToIndices<10>())>);
  static_assert(
      std::is_same_v<pp1::Indices<2, 4, 6>,
                     decltype(pp1::Slice<"2:-2:2">::ToIndices<10>())>);
  static_assert(
      std::is_same_v<pp1::Indices<8, 6, 4>,
                     decltype(pp1::Slice<"-2:2:-2">::ToIndices<10>())>);
}
