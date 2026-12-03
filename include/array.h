#ifndef _PP1_ARRAY_H_
#define _PP1_ARRAY_H_

#include <algorithm>
#include <array>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <numeric>
#include <vector>

#include "arraydata.h"
#include "domain.h"
#include "index.h"
#include "pp1_type.h"
#include "pp1_utility.h"

namespace pp1 {
template <typename T, size_t FirstDimension, size_t... RestDimensions>
class Array;
}
namespace helper {

template <typename T, typename U, size_t Dim>
struct AppendDim;

template <typename T, size_t... Dims, size_t Dim>
struct AppendDim<T, pp1::Array<T, Dims...>, Dim> {
  using type = pp1::Array<T, Dims..., Dim>;
};

template <typename T, size_t... Dims>
struct TransposedArray;

template <typename T, size_t FirstDimension>
struct TransposedArray<T, FirstDimension> {
  using type = pp1::Array<T, FirstDimension>;
};

template <typename T, size_t FirstDimension, size_t... RestDimensions>
struct TransposedArray<T, FirstDimension, RestDimensions...> {
  using reverse_rests = typename TransposedArray<T, RestDimensions...>::type;
  using type = typename AppendDim<T, reverse_rests, FirstDimension>::type;
};

template <size_t Rank, int... DimAxes>
consteval bool HaveValidAxes() {
  if constexpr (sizeof...(DimAxes) != Rank) {
    return false;
  }
  constexpr std::array<int, Rank> sig_indices{DimAxes...};
  std::vector<bool> verify(Rank);

  for (int i = 0; i < Rank; ++i) {
    const int sig_idx = sig_indices.at(i);
    const size_t norm_idx = sig_idx >= 0 ? static_cast<size_t>(sig_idx)
                                         : static_cast<size_t>(Rank + sig_idx);
    if (norm_idx >= Rank || verify.at(norm_idx)) {
      return false;
    }
    verify[norm_idx] = true;
  }
  return true;
}

template <size_t N, size_t First, size_t... Dimensions>
struct AxisNth : AxisNth<N - 1, Dimensions...> {};

template <size_t First, size_t... Dimensions>
struct AxisNth<0, First, Dimensions...> {
  static constexpr size_t value = First;
};

template <typename, typename>
struct ValidForMul;

template <size_t... DimsA, size_t... DimsB>
struct ValidForMul<pp1::Domain<DimsA...>, pp1::Domain<DimsB...>> {
  static constexpr bool value_ = []() {
    constexpr std::array<size_t, sizeof...(DimsA)> dim_a{DimsA...};
    constexpr std::array<size_t, sizeof...(DimsB)> dim_b{DimsB...};

    if (dim_a.empty() || dim_b.empty()) {
      return false;
    } else if (dim_a.size() == 1 && dim_b.size() == 1) {
      return dim_a.front() == dim_b.front();
    }

    constexpr size_t axis_b = dim_b.size() == 1 ? 0 : dim_b.size() - 2;
    if (dim_a.back() != dim_b.at(axis_b)) {
      return false;
    }

    // check whether they are broadcast-compatible.
    for (int i_a = std::ssize(dim_a) - 3, i_b = static_cast<int>(axis_b) - 1;
         i_a >= 0 && i_b >= 0; --i_a, --i_b) {
      const size_t d_a = dim_a.at(i_a);
      const size_t d_b = dim_b.at(i_b);
      if (d_a != d_b && d_a != 1 && d_b != 1) {
        return false;
      }
    }

    return true;
  }();
};

template <typename, size_t, size_t>
struct AxisNthBroadcasting;

template <size_t... Dims, size_t Offset, size_t Nth>
struct AxisNthBroadcasting<pp1::Domain<Dims...>, Offset, Nth> {
  static constexpr size_t value = []() {
    if constexpr (Nth >= Offset) {
      return AxisNth<Nth - Offset, Dims...>::value;
    } else {
      return 1ULL;
    }
  }();
};

template <typename, typename, size_t>
class BroadCastedDim;

template <size_t... DimA, size_t... DimB, size_t Index>
class BroadCastedDim<pp1::Domain<DimA...>, pp1::Domain<DimB...>, Index> {
 private:
  static constexpr size_t rank_a_ = pp1::Domain<DimA...>::Rank();
  static constexpr size_t rank_b_ = pp1::Domain<DimB...>::Rank();
  static constexpr size_t max_rank_ = std::max(rank_a_, rank_b_);

  static constexpr size_t dim_val_a_i_ =
      AxisNthBroadcasting<pp1::Domain<DimA...>, max_rank_ - rank_a_,
                          Index>::value;
  static constexpr size_t dim_val_b_i_ =
      AxisNthBroadcasting<pp1::Domain<DimB...>, max_rank_ - rank_b_,
                          Index>::value;

  static_assert(dim_val_a_i_ == dim_val_b_i_ || dim_val_a_i_ == 1 ||
                dim_val_b_i_ == 1);

 public:
  static constexpr size_t value = std::max(dim_val_a_i_, dim_val_b_i_);
};

template <typename, size_t, size_t, typename, typename, typename>
class ArrayProductImpl;

template <typename T, size_t RowDim, size_t ColDim, size_t... DimA,
          size_t... DimB, size_t... Indices>
class ArrayProductImpl<T, RowDim, ColDim, pp1::Domain<DimA...>,
                       pp1::Domain<DimB...>,
                       std::integer_sequence<size_t, Indices...>> {
 private:
 public:
  using type =
      pp1::Array<T,
                 BroadCastedDim<pp1::Domain<DimA...>, pp1::Domain<DimB...>,
                                Indices>::value...,
                 RowDim, ColDim>;
};

template <typename T, typename ArrA, typename ArrB>
class ArrayProduct;

template <typename T, typename U, typename V, size_t SameDim>
class ArrayProduct<T, pp1::Array<U, SameDim>, pp1::Array<V, SameDim>> {
 public:
  using type = typename pp1::Array<T, 1>;
};

template <typename T, typename U, typename V, size_t... DimsA, size_t DimB>
class ArrayProduct<T, pp1::Array<U, DimsA...>, pp1::Array<V, DimB>> {
 private:
  using type_domain_a = typename pp1::Array<U, DimsA...>::domain;

  static constexpr size_t rank_a_ = type_domain_a::Rank();
  static_assert(AxisNth<rank_a_ - 1, DimsA...>::value == DimB);

 public:
  using type = typename pp1::Array<T, DimsA...>;
};

template <typename T, typename U, typename V, size_t... DimsA, size_t... DimsB>
class ArrayProduct<T, pp1::Array<U, DimsA...>, pp1::Array<V, DimsB...>> {
 private:
  using type_domain_a = typename pp1::Array<U, DimsA...>::domain;
  using type_domain_b = typename pp1::Array<V, DimsB...>::domain;

  static constexpr size_t rank_a_ = type_domain_a::Rank();
  static constexpr size_t rank_b_ = type_domain_b::Rank();

  static_assert(rank_a_ >= 2 && rank_b_ >= 2);
  static_assert(AxisNth<rank_a_ - 1, DimsA...>::value ==
                AxisNth<rank_b_ - 2, DimsB...>::value);

  static constexpr size_t broadcast_size_ = std::max(rank_a_, rank_b_) - 2U;

  static constexpr size_t row_dim_ = AxisNth<rank_a_ - 2, DimsA...>::value;
  static constexpr size_t col_dim_ = AxisNth<rank_b_ - 1, DimsB...>::value;

 public:
  using type = typename ArrayProductImpl<
      T, row_dim_, col_dim_, type_domain_a, type_domain_b,
      std::make_index_sequence<broadcast_size_>>::type;
};

}  // namespace helper
namespace pp1 {

template <typename T, bool Const, size_t FirstDimension,
          size_t... RestDimensions>
class ArrayIterator {
 public:
  using iterator_category = std::random_access_iterator_tag;
  using value_type = T;
  using difference_type = std::ptrdiff_t;
  using pointer = std::conditional_t<Const, const T*, T*>;
  using reference = std::conditional_t<Const, const T&, T&>;
  using domain = Domain<FirstDimension, RestDimensions...>;

  ArrayIterator() = delete;
  ArrayIterator(std::shared_ptr<ArrayData<T>> data,
                const std::vector<size_t>& strides,
                const std::vector<std::vector<size_t>>& offsets,
                const size_t total_elems, const size_t cursor) noexcept;
  ArrayIterator(const ArrayIterator& rhs);

  template <bool OtherConst>
  ArrayIterator(ArrayIterator<T, OtherConst, FirstDimension, RestDimensions...>&
                    other) noexcept
    requires(Const && !OtherConst);

  ArrayIterator& operator=(const ArrayIterator& rhs);

  size_t ToIndex() const noexcept;

  reference operator*() const noexcept;
  pointer operator->() const noexcept;
  reference operator[](difference_type n) const noexcept;

  ArrayIterator& operator++() noexcept;
  ArrayIterator operator++(int) noexcept;
  ArrayIterator& operator--() noexcept;
  ArrayIterator operator--(int) noexcept;

  ArrayIterator& operator+=(difference_type offset) noexcept;
  ArrayIterator& operator-=(difference_type offset) noexcept;

  template <typename U, bool UConst, size_t UFirstDimension,
            size_t... URestDimensions>
  friend ArrayIterator<U, UConst, UFirstDimension, URestDimensions...>
  operator+(ArrayIterator<U, UConst, UFirstDimension, URestDimensions...> it,
            ArrayIterator<U, UConst, UFirstDimension,
                          URestDimensions...>::difference_type offset) noexcept;

  template <typename U, bool UConst, size_t UFirstDimension,
            size_t... URestDimensions>
  friend ArrayIterator<U, UConst, UFirstDimension, URestDimensions...>
  operator+(ArrayIterator<U, UConst, UFirstDimension,
                          URestDimensions...>::difference_type offset,
            ArrayIterator<U, UConst, UFirstDimension, URestDimensions...>
                it) noexcept;

  template <typename U, bool UConst, size_t UFirstDimension,
            size_t... URestDimensions>
  friend ArrayIterator<U, UConst, UFirstDimension, URestDimensions...>
  operator-(ArrayIterator<U, UConst, UFirstDimension, URestDimensions...> it,
            ArrayIterator<U, UConst, UFirstDimension,
                          URestDimensions...>::difference_type offset) noexcept;

  template <typename U, bool LConst, bool RConst, size_t UFirstDimension,
            size_t... URestDimensions>
  friend ArrayIterator<U, false, UFirstDimension,
                       URestDimensions...>::difference_type
  operator-(ArrayIterator<U, LConst, UFirstDimension, URestDimensions...> lhs,
            ArrayIterator<U, RConst, UFirstDimension, URestDimensions...>
                rhs) noexcept;

  template <typename U, bool LConst, bool RConst, size_t UFirstDimension,
            size_t... URestDimensions>
  friend bool operator==(
      ArrayIterator<U, LConst, UFirstDimension, URestDimensions...> lhs,
      ArrayIterator<U, RConst, UFirstDimension, URestDimensions...>
          rhs) noexcept;

  template <typename U, bool LConst, bool RConst, size_t UFirstDimension,
            size_t... URestDimensions>
  friend bool operator<(
      ArrayIterator<U, LConst, UFirstDimension, URestDimensions...> lhs,
      ArrayIterator<U, RConst, UFirstDimension, URestDimensions...>
          rhs) noexcept;

  template <typename U, bool LConst, bool RConst, size_t UFirstDimension,
            size_t... URestDimensions>
  friend bool operator>(
      ArrayIterator<U, LConst, UFirstDimension, URestDimensions...> lhs,
      ArrayIterator<U, RConst, UFirstDimension, URestDimensions...>
          rhs) noexcept;

  template <typename U, bool LConst, bool RConst, size_t UFirstDimension,
            size_t... URestDimensions>
  friend bool operator<=(
      ArrayIterator<U, LConst, UFirstDimension, URestDimensions...> lhs,
      ArrayIterator<U, RConst, UFirstDimension, URestDimensions...>
          rhs) noexcept;

  template <typename U, bool LConst, bool RConst, size_t UFirstDimension,
            size_t... URestDimensions>
  friend bool operator>=(
      ArrayIterator<U, LConst, UFirstDimension, URestDimensions...> lhs,
      ArrayIterator<U, RConst, UFirstDimension, URestDimensions...>
          rhs) noexcept;

 private:
  std::shared_ptr<ArrayData<T>> data_;
  std::vector<size_t> strides_;
  std::vector<std::vector<size_t>> offsets_;
  size_t total_elems_;
  size_t cursor_;
};

template <typename T, bool Const, size_t FirstDimension,
          size_t... RestDimensions>
ArrayIterator<T, Const, FirstDimension, RestDimensions...>::ArrayIterator(
    std::shared_ptr<ArrayData<T>> data, const std::vector<size_t>& strides,
    const std::vector<std::vector<size_t>>& offsets, const size_t total_elems,
    const size_t cursor) noexcept
    : data_(data),
      strides_(strides),
      offsets_(offsets),
      total_elems_(total_elems),
      cursor_(cursor) {}

template <typename T, bool Const, size_t FirstDimension,
          size_t... RestDimensions>
ArrayIterator<T, Const, FirstDimension, RestDimensions...>::ArrayIterator(
    const ArrayIterator& rhs)
    : data_(rhs.data_),
      strides_(rhs.strides_),
      offsets_(rhs.offsets_),
      total_elems_(rhs.total_elems_),
      cursor_(rhs.cursor_) {}

template <typename T, bool Const, size_t FirstDimension,
          size_t... RestDimensions>
ArrayIterator<T, Const, FirstDimension, RestDimensions...>&
ArrayIterator<T, Const, FirstDimension, RestDimensions...>::operator=(
    const ArrayIterator& rhs) {
  data_ = rhs.data_;
  strides_ = rhs.strides_;
  offsets_ = rhs.offsets_;
  total_elems_ = rhs.total_elems_;
  cursor_ = rhs.cursor_;
  return *this;
}

template <typename T, bool Const, size_t FirstDimension,
          size_t... RestDimensions>
template <bool OtherConst>
ArrayIterator<T, Const, FirstDimension, RestDimensions...>::ArrayIterator(
    ArrayIterator<T, OtherConst, FirstDimension, RestDimensions...>&
        other) noexcept
  requires(Const && !OtherConst)
    : data_(other.data_),
      strides_(other.strides_),
      offsets_(other.offsets_),
      total_elems_(other.total_elems_),
      cursor_(other.cursor_) {}

template <typename T, bool Const, size_t FirstDimension,
          size_t... RestDimensions>
size_t ArrayIterator<T, Const, FirstDimension, RestDimensions...>::ToIndex()
    const noexcept {
  constexpr auto domain_strides = domain::Strides();
  const size_t orig_rank = strides_.size();
  const size_t rank_offset = orig_rank - domain_strides.size();
  std::vector<size_t> indices(orig_rank);
  for (size_t i = 0; i < rank_offset; ++i) {
    indices[i] = offsets_.at(i).empty() ? 0 : offsets_.at(i).front();
  }
  size_t copied_cursor = cursor_;
  for (size_t i = rank_offset; i < orig_rank && copied_cursor; ++i) {
    indices[i] = copied_cursor / domain_strides.at(i - rank_offset);
    copied_cursor %= domain_strides.at(i - rank_offset);
  }
  return std::inner_product(strides_.begin(), strides_.end(), indices.begin(),
                            0ULL);
}

template <typename T, bool Const, size_t FirstDimension,
          size_t... RestDimensions>
ArrayIterator<T, Const, FirstDimension, RestDimensions...>::reference
ArrayIterator<T, Const, FirstDimension, RestDimensions...>::operator*()
    const noexcept {
  return data_->NthElement(ToIndex());
}

template <typename T, bool Const, size_t FirstDimension,
          size_t... RestDimensions>
ArrayIterator<T, Const, FirstDimension, RestDimensions...>::pointer
ArrayIterator<T, Const, FirstDimension, RestDimensions...>::operator->()
    const noexcept {
  return &(data_->NthElement(ToIndex()));
}

template <typename T, bool Const, size_t FirstDimension,
          size_t... RestDimensions>
ArrayIterator<T, Const, FirstDimension, RestDimensions...>::reference
ArrayIterator<T, Const, FirstDimension, RestDimensions...>::operator[](
    difference_type n) const noexcept {
  return data_->NthElement(ToIndex());
}

template <typename T, bool Const, size_t FirstDimension,
          size_t... RestDimensions>
ArrayIterator<T, Const, FirstDimension, RestDimensions...>& ArrayIterator<
    T, Const, FirstDimension, RestDimensions...>::operator++() noexcept {
  if (cursor_ < total_elems_) {
    ++cursor_;
  }
  return *this;
}

template <typename T, bool Const, size_t FirstDimension,
          size_t... RestDimensions>
ArrayIterator<T, Const, FirstDimension, RestDimensions...>
ArrayIterator<T, Const, FirstDimension, RestDimensions...>::operator++(
    int) noexcept {
  auto ret = *this;
  this->operator++();
  return ret;
}

template <typename T, bool Const, size_t FirstDimension,
          size_t... RestDimensions>
ArrayIterator<T, Const, FirstDimension, RestDimensions...>& ArrayIterator<
    T, Const, FirstDimension, RestDimensions...>::operator--() noexcept {
  if (cursor_ > 0) {
    --cursor_;
  }
  // not throwing an exception for --begin()
  // A caller's responsibility not to call --begin()
  return *this;
}

template <typename T, bool Const, size_t FirstDimension,
          size_t... RestDimensions>
ArrayIterator<T, Const, FirstDimension, RestDimensions...>
ArrayIterator<T, Const, FirstDimension, RestDimensions...>::operator--(
    int) noexcept {
  auto ret = *this;
  this->operator--();
  return ret;
}

template <typename T, bool Const, size_t FirstDimension,
          size_t... RestDimensions>
ArrayIterator<T, Const, FirstDimension, RestDimensions...>&
ArrayIterator<T, Const, FirstDimension, RestDimensions...>::operator+=(
    difference_type offset) noexcept {
  const size_t capped =
      offset < 0 && (cursor_ + offset) > cursor_ ? 0 : cursor_ + offset;
  cursor_ = std::min(total_elems_, capped);
  return *this;
}

template <typename T, bool Const, size_t FirstDimension,
          size_t... RestDimensions>
ArrayIterator<T, Const, FirstDimension, RestDimensions...>&
ArrayIterator<T, Const, FirstDimension, RestDimensions...>::operator-=(
    difference_type offset) noexcept {
  const size_t capped = offset > 0 && offset > cursor_ ? 0 : cursor_ - offset;
  cursor_ = std::min(total_elems_, capped);
  return *this;
}

template <typename U, bool UConst, size_t UFirstDimension,
          size_t... URestDimensions>
ArrayIterator<U, UConst, UFirstDimension, URestDimensions...> operator+(
    ArrayIterator<U, UConst, UFirstDimension, URestDimensions...> it,
    typename ArrayIterator<U, UConst, UFirstDimension,
                           URestDimensions...>::difference_type
        offset) noexcept {
  return it.operator+=(offset);
}

template <typename U, bool UConst, size_t UFirstDimension,
          size_t... URestDimensions>
ArrayIterator<U, UConst, UFirstDimension, URestDimensions...> operator+(
    typename ArrayIterator<U, UConst, UFirstDimension,
                           URestDimensions...>::difference_type offset,
    ArrayIterator<U, UConst, UFirstDimension, URestDimensions...> it) noexcept {
  return it.operator+=(offset);
}

template <typename U, bool UConst, size_t UFirstDimension,
          size_t... URestDimensions>
ArrayIterator<U, UConst, UFirstDimension, URestDimensions...> operator-(
    ArrayIterator<U, UConst, UFirstDimension, URestDimensions...> it,
    typename ArrayIterator<U, UConst, UFirstDimension,
                           URestDimensions...>::difference_type
        offset) noexcept {
  return it.operator-=(offset);
}

template <typename U, bool LConst, bool RConst, size_t UFirstDimension,
          size_t... URestDimensions>
ArrayIterator<U, false, UFirstDimension, URestDimensions...>::difference_type
operator-(ArrayIterator<U, LConst, UFirstDimension, URestDimensions...> lhs,
          ArrayIterator<U, RConst, UFirstDimension, URestDimensions...>
              rhs) noexcept {
  using diff_type = ArrayIterator<U, false, UFirstDimension,
                                  URestDimensions...>::difference_type;
  return static_cast<diff_type>(lhs.cursor_) -
         static_cast<diff_type>(rhs.cursor_);
}

template <typename U, bool LConst, bool RConst, size_t UFirstDimension,
          size_t... URestDimensions>
bool operator==(
    ArrayIterator<U, LConst, UFirstDimension, URestDimensions...> lhs,
    ArrayIterator<U, RConst, UFirstDimension, URestDimensions...>
        rhs) noexcept {
  return lhs.cursor_ == rhs.cursor_ &&  // same index
         lhs.data_ == rhs.data_ &&      // backed by same data
         lhs.strides_ == rhs.strides_ && lhs.offsets_ == rhs.offsets_;
}

template <typename U, bool LConst, bool RConst, size_t UFirstDimension,
          size_t... URestDimensions>
bool operator<(
    ArrayIterator<U, LConst, UFirstDimension, URestDimensions...> lhs,
    ArrayIterator<U, RConst, UFirstDimension, URestDimensions...>
        rhs) noexcept {
  return lhs.cursor_ < rhs.cursor_;
}

template <typename U, bool LConst, bool RConst, size_t UFirstDimension,
          size_t... URestDimensions>
bool operator>(
    ArrayIterator<U, LConst, UFirstDimension, URestDimensions...> lhs,
    ArrayIterator<U, RConst, UFirstDimension, URestDimensions...>
        rhs) noexcept {
  return lhs.cursor_ > rhs.cursor_;
}

template <typename U, bool LConst, bool RConst, size_t UFirstDimension,
          size_t... URestDimensions>
bool operator<=(
    ArrayIterator<U, LConst, UFirstDimension, URestDimensions...> lhs,
    ArrayIterator<U, RConst, UFirstDimension, URestDimensions...>
        rhs) noexcept {
  return lhs.cursor_ <= rhs.cursor_;
}

template <typename U, bool LConst, bool RConst, size_t UFirstDimension,
          size_t... URestDimensions>
bool operator>=(
    ArrayIterator<U, LConst, UFirstDimension, URestDimensions...> lhs,
    ArrayIterator<U, RConst, UFirstDimension, URestDimensions...>
        rhs) noexcept {
  return lhs.cursor_ >= rhs.cursor_;
}

template <typename T = Types::DefaultRealT, size_t FirstDimension = 0,
          size_t... RestDimensions>
class Array {
 public:
  using reference = T&;
  using const_reference = std::add_const_t<T>&;
  using size_type = size_t;
  using difference_type = ptrdiff_t;
  using value_type = T;
  using pointer = T*;
  using const_pointer = std::add_const_t<T>*;
  using domain = Domain<FirstDimension, RestDimensions...>;
  using iterator = ArrayIterator<T, false, FirstDimension, RestDimensions...>;
  using const_iterator =
      ArrayIterator<T, true, FirstDimension, RestDimensions...>;

  constexpr Array(const Array& other) noexcept;
  constexpr Array(const Array&& other) noexcept;

  constexpr Array& operator=(const Array& other) noexcept;
  constexpr Array& operator=(Array&& other) noexcept;

  constexpr Array(
      const AllocationType alloc_type = AllocationType::MainMemoryPacked)
    requires std::default_initializable<T>;

  template <std::input_iterator IT>
  constexpr Array(
      IT begin, IT end,
      const AllocationType alloc_type = AllocationType::MainMemoryPacked)
    requires std::copyable<T>;

  constexpr Array(
      std::initializer_list<T> init_list,
      const AllocationType alloc_type = AllocationType::MainMemoryPacked)
    requires std::copyable<T>;

  constexpr Array(
      const std::vector<T>& from_vec,
      const AllocationType alloc_type = AllocationType::MainMemoryPacked)
    requires std::copyable<T>;

  constexpr Array(
      T&& t, const AllocationType alloc_type = AllocationType::MainMemoryPacked)
    requires(std::copy_constructible<T> && !IsMDInitList<T>::value &&
             !IsSeq<T>::value);

  template <typename FirstTuple, typename... RestTuples>
  constexpr Array(const AllocationType alloc_type, FirstTuple&& first_elem,
                  RestTuples&&... rest_elems)
    requires TupleForT<T, FirstTuple> && (TupleForT<T, RestTuples> && ...);

  template <typename U, typename V>
  constexpr Array(
      const MDInitList<T, U, V, FirstDimension, RestDimensions...>&
          md_init_list,
      const AllocationType alloc_type = AllocationType::MainMemoryPacked);

  constexpr Array(
      const Seq<T, FirstDimension, RestDimensions...>& seq,
      const AllocationType alloc_type = AllocationType::MainMemoryPacked)
    requires std::semiregular<T> && std::equality_comparable<T>;

  constexpr Array(std::shared_ptr<ArrayData<T>> data,
                  const std::vector<size_t> strides,
                  const std::vector<std::vector<size_t>> offsets) noexcept;

  constexpr size_t Size() const noexcept;

  constexpr size_t size() const noexcept;  // compatibility with Container

  template <size_t RhsFirstDimension, size_t... RhsRestDimensions>
  constexpr Array<T, RhsFirstDimension, RhsRestDimensions...> Reshape(
      const Domain<RhsFirstDimension, RhsRestDimensions...>& dim_to_shape);

  template <typename Self>
  constexpr T& operator[](this Self&&, const size_t index)
    requires(sizeof...(RestDimensions) == 0);

  constexpr Array<T, RestDimensions...> operator[](const size_t index)
    requires(sizeof...(RestDimensions) != 0);

  template <size_t... Indexes>
  constexpr Array<T, (sizeof...(Indexes)), RestDimensions...> operator[](
      const Indices<Indexes...>& indices) const;

  template <int... SigIndexes>
  constexpr Array<T, (sizeof...(SigIndexes)), RestDimensions...> operator[](
      const SigIndices<SigIndexes...>& sig_indices) const;

  template <SliceNotation Notation>
  constexpr auto operator[](const Slice<Notation>& slice) const
      -> Array<T, Slice<Notation>::template ToIndices<FirstDimension>().Size(),
               RestDimensions...>;

  iterator begin();
  iterator end();

  const_iterator begin() const;
  const_iterator end() const;

  const_iterator cbegin() const;
  const_iterator cend() const;

  constexpr helper::TransposedArray<T, FirstDimension, RestDimensions...>::type
  Transpose() const;

  template <int... DimAxes>
  constexpr Array<
      T, helper::AxisNth<(DimAxes < 0 ? domain::Rank() + DimAxes : DimAxes),
                         FirstDimension, RestDimensions...>::value...>
  Transpose() const
    requires(helper::HaveValidAxes<domain::Rank(), DimAxes...>());

  template <typename U>
  Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...> operator*(
      const U& scalar) const
    requires(Multipliable<T, U> && (std::copyable<std::common_type_t<T, U>>));

  template <typename U>
  Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...> operator/(
      const U& scalar) const
    requires(Divisable<T, U> && (std::copyable<std::common_type_t<T, U>>));

  template <typename U>
  Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...> operator+(
      const U& scalar) const
    requires(Addable<T, U> && (std::copyable<std::common_type_t<T, U>>));

  template <typename U>
  Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...> operator-(
      const U& scalar) const
    requires(Subtractable<T, U> && (std::copyable<std::common_type_t<T, U>>));

  template <typename U>
  Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...> operator*(
      const Array<U, FirstDimension, RestDimensions...>& rhs)
    requires(Multipliable<T, U> && std::copyable<std::common_type_t<T, U>>);

  template <typename U>
  Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...> operator/(
      const Array<U, FirstDimension, RestDimensions...>& rhs)
    requires(Divisable<T, U> && std::copyable<std::common_type_t<T, U>>);

  template <typename U>
  Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...> operator+(
      const Array<U, FirstDimension, RestDimensions...>& rhs)
    requires(Addable<T, U> && std::copyable<std::common_type_t<T, U>>);

  template <typename U>
  Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...> operator-(
      const Array<U, FirstDimension, RestDimensions...>& rhs)
    requires(Subtractable<T, T> && std::copyable<std::common_type_t<T, U>>);

  Array& operator*=(const T& scalar)
    requires Multipliable<T, T>;

  Array& operator/=(const T& scalar)
    requires Divisable<T, T>;

  Array& operator+=(const T& scalar)
    requires Addable<T, T>;

  Array& operator-=(const T& scalar)
    requires Subtractable<T, T>;

  Array& operator*=(const Array& rhs)
    requires Multipliable<T, T>;

  Array& operator/=(const Array& rhs)
    requires Divisable<T, T>;

  Array& operator+=(const Array& rhs)
    requires Addable<T, T>;

  Array& operator-=(const Array& rhs)
    requires Subtractable<T, T>;

  template <typename U, size_t RhsFirstDimension, size_t... RhsRestDimensions,
            typename TU = std::common_type_t<T, U>>
  typename helper::ArrayProduct<
      TU, Array<T, FirstDimension, RestDimensions...>,
      Array<U, RhsFirstDimension, RhsRestDimensions...>>::type
  Mul(const Array<U, RhsFirstDimension, RhsRestDimensions...>& rhs) const
    requires(Multipliable<T, U> && Addable<T, U> &&
             std::copyable<std::common_type_t<T, U>> &&
             std::is_convertible_v<std::common_type_t<T, U>, TU> &&
             helper::ValidForMul<
                 domain, typename Array<U, RhsFirstDimension,
                                        RhsRestDimensions...>::domain>::value_);

 private:
  template <typename U>
  Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...>
  CompactAndOp(const U& scalar, const ArithmeticOps op) const;

  template <typename U>
  Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...>
  CompactAndOp(const Array<U, FirstDimension, RestDimensions...>& rhs,
               const ArithmeticOps op) const;

  std::shared_ptr<ArrayData<T>> data_;
  std::vector<size_t> strides_;
  std::vector<std::vector<size_t>> offsets_;
};

template <typename T, size_t FirstDimension, size_t... RestDimensions>
constexpr Array<T, FirstDimension, RestDimensions...>::Array(
    const Array& other) noexcept
    : data_(other.data_), strides_(other.strides_), offsets_(other.offsets_) {}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
constexpr Array<T, FirstDimension, RestDimensions...>::Array(
    const Array&& other) noexcept
    : data_(std::move(other.data_)),
      strides_(std::move(other.strides_)),
      offsets_(std::move(other.offsets_)) {}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
constexpr Array<T, FirstDimension, RestDimensions...>&
Array<T, FirstDimension, RestDimensions...>::operator=(
    const Array<T, FirstDimension, RestDimensions...>& other) noexcept {
  this->data_ = other.data_;
  this->strides_ = other.strides_;
  this->offsets_ = other.offsets_;
  return *this;
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
constexpr Array<T, FirstDimension, RestDimensions...>&
Array<T, FirstDimension, RestDimensions...>::operator=(
    Array<T, FirstDimension, RestDimensions...>&& other) noexcept {
  this->data_ = std::move(other.data_);
  this->strides_ = std::move(other.strides_);
  this->offsets_ = std::move(other.offsets_);
  return *this;
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
constexpr Array<T, FirstDimension, RestDimensions...>::Array(
    const AllocationType alloc_type)
  requires std::default_initializable<T>
    : data_(std::make_shared<ArrayData<T>>(alloc_type, domain())),
      strides_(domain::StrideVec()),
      offsets_(domain::Rank()) {}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <std::input_iterator IT>
constexpr Array<T, FirstDimension, RestDimensions...>::Array(
    IT begin, IT end, const AllocationType alloc_type)
  requires std::copyable<T>
    : data_(std::make_shared<ArrayData<T>>(alloc_type, domain(), begin, end)),
      strides_(domain::StrideVec()),
      offsets_(domain::Rank()) {}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
constexpr Array<T, FirstDimension, RestDimensions...>::Array(
    std::initializer_list<T> init_list, const AllocationType alloc_type)
  requires std::copyable<T>
    : data_(std::make_shared<ArrayData<T>>(alloc_type, domain(),
                                           init_list.begin(), init_list.end())),
      strides_(domain::StrideVec()),
      offsets_(domain::Rank()) {}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
constexpr Array<T, FirstDimension, RestDimensions...>::Array(
    const std::vector<T>& from_vec, const AllocationType alloc_type)
  requires std::copyable<T>
    : data_(std::make_shared<ArrayData<T>>(alloc_type, domain(),
                                           from_vec.begin(), from_vec.end())),
      strides_(domain::StrideVec()),
      offsets_(domain::Rank()) {}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
constexpr Array<T, FirstDimension, RestDimensions...>::Array(
    T&& t, const AllocationType alloc_type)
  requires(std::copy_constructible<T> && !IsMDInitList<T>::value &&
           !IsSeq<T>::value)
    : data_(std::make_shared<ArrayData<T>>(alloc_type, domain(),
                                           std::forward<T>(t))),
      strides_(domain::StrideVec()),
      offsets_(domain::Rank()) {}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <typename FirstTuple, typename... RestTuples>
constexpr Array<T, FirstDimension, RestDimensions...>::Array(
    const AllocationType alloc_type, FirstTuple&& first_elem,
    RestTuples&&... rest_elems)
  requires TupleForT<T, FirstTuple> && (TupleForT<T, RestTuples> && ...)
    : data_(std::make_shared<ArrayData<T>>(
          alloc_type, domain(), std::forward<FirstTuple>(first_elem),
          std::forward<RestTuples>(rest_elems)...)),
      strides_(domain::StrideVec()),
      offsets_(domain::Rank()) {}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <typename U, typename V>
constexpr Array<T, FirstDimension, RestDimensions...>::Array(
    const MDInitList<T, U, V, FirstDimension, RestDimensions...>& md_init_list,
    const AllocationType alloc_type)
    : data_(std::make_shared<ArrayData<T>>(
          alloc_type, domain(), md_init_list.begin(), md_init_list.end())),
      strides_(domain::StrideVec()),
      offsets_(domain::Rank()) {}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
constexpr Array<T, FirstDimension, RestDimensions...>::Array(
    const Seq<T, FirstDimension, RestDimensions...>& seq,
    const AllocationType alloc_type)
  requires std::semiregular<T> && std::equality_comparable<T>
    : data_(std::make_shared<ArrayData<T>>(alloc_type, seq)),
      strides_(domain::StrideVec()),
      offsets_(domain::Rank()) {}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
constexpr Array<T, FirstDimension, RestDimensions...>::Array::Array(
    std::shared_ptr<ArrayData<T>> data, const std::vector<size_t> strides,
    const std::vector<std::vector<size_t>> offsets) noexcept
    : data_(data), strides_(std::move(strides)), offsets_(std::move(offsets)) {}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
constexpr size_t Array<T, FirstDimension, RestDimensions...>::Size()
    const noexcept {
  return domain::Size();
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
constexpr size_t Array<T, FirstDimension, RestDimensions...>::size()
    const noexcept {
  return domain::Size();
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <size_t RhsFirstDimension, size_t... RhsRestDimensions>
constexpr Array<T, RhsFirstDimension, RhsRestDimensions...>
Array<T, FirstDimension, RestDimensions...>::Reshape(
    const Domain<RhsFirstDimension, RhsRestDimensions...>& domain_to_shape) {
  static_assert(domain_to_shape.Size() == domain().Size(),
                "Cannot reshape with the given dimension");

  auto reshaped_data = std::make_shared<ArrayData<T>>(
      data_->AllocType(), domain_to_shape, begin(), end());
  return {reshaped_data, domain_to_shape.StrideVec(),
          std::vector<std::vector<size_t>>(domain_to_shape.Rank())};
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <typename Self>
constexpr T& Array<T, FirstDimension, RestDimensions...>::operator[](
    this Self&& self, const size_t index)
  requires(sizeof...(RestDimensions) == 0)
{
  assert(index < FirstDimension && "Out of bound");

  size_t data_offset = 0;
  for (size_t i = 0, orig_rank = self.strides_.size(); i < orig_rank; ++i) {
    const bool has_slice_index = !self.offsets_.at(i).empty();
    const size_t stride_offset =
        i == orig_rank - 1
            ? (has_slice_index ? self.offsets_.at(i).at(index) : index)
            : (has_slice_index ? self.offsets_.at(i).front() : 0);
    data_offset += stride_offset * self.strides_.at(i);
  }
  return self.data_->NthElement(data_offset);
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
constexpr Array<T, RestDimensions...>
Array<T, FirstDimension, RestDimensions...>::operator[](const size_t index)
  requires(sizeof...(RestDimensions) != 0)
{
  const size_t rank_nth = strides_.size() - domain::Rank();
  std::vector<std::vector<size_t>> subarr_offsets(offsets_);

  if (subarr_offsets.at(rank_nth).empty()) {
    subarr_offsets[rank_nth].emplace_back(index);
  } else {
    const auto& offset_vec = subarr_offsets.at(rank_nth);
    if (offset_vec.size() <= index) {
      throw std::out_of_range("Out of bound");
    }
    const size_t off_index = offset_vec.at(index);
    subarr_offsets[rank_nth].clear();
    subarr_offsets[rank_nth].emplace_back(off_index);
  }

  return {data_, strides_, subarr_offsets};
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <size_t... Indexes>
constexpr Array<T, (sizeof...(Indexes)), RestDimensions...>
Array<T, FirstDimension, RestDimensions...>::operator[](
    const Indices<Indexes...>& indices) const {
  constexpr size_t max_index = Max<Indexes...>();
  static_assert((max_index < FirstDimension), "Out of range");
  const size_t rank_nth = strides_.size() - domain::Rank();

  if (offsets_.size() > rank_nth && !offsets_.at(rank_nth).empty() &&
      offsets_.at(rank_nth).size() < max_index) {
    throw std::out_of_range("Out of range");
  }

  std::vector<std::vector<size_t>> subarr_offsets(offsets_);
  std::array<size_t, sizeof...(Indexes)> index_arr{Indexes...};
  while (subarr_offsets.size() <= rank_nth) {
    subarr_offsets.emplace_back();
  }

  if (!subarr_offsets.at(rank_nth).empty()) {
    auto& offset_vec = subarr_offsets[rank_nth];
    std::transform(
        index_arr.begin(), index_arr.end(), index_arr.begin(),
        [&offset_vec](const size_t idx) { return offset_vec.at(idx); });
  }
  std::copy(index_arr.begin(), index_arr.end(),
            std::back_inserter(subarr_offsets[rank_nth]));
  return {data_, strides_, subarr_offsets};
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <int... SigIndexes>
constexpr Array<T, (sizeof...(SigIndexes)), RestDimensions...>
Array<T, FirstDimension, RestDimensions...>::operator[](
    const SigIndices<SigIndexes...>& sig_indices) const {
  return operator[](sig_indices.ToIndices());
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <SliceNotation Notation>
constexpr auto Array<T, FirstDimension, RestDimensions...>::operator[](
    const Slice<Notation>& slice) const
    -> Array<T, Slice<Notation>::template ToIndices<FirstDimension>().Size(),
             RestDimensions...> {
  return operator[](Slice<Notation>::template ToIndices<FirstDimension>());
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Array<T, FirstDimension, RestDimensions...>::iterator
Array<T, FirstDimension, RestDimensions...>::begin() {
  return {data_, strides_, offsets_, domain::Size(), 0};
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Array<T, FirstDimension, RestDimensions...>::iterator
Array<T, FirstDimension, RestDimensions...>::end() {
  constexpr size_t size = domain::Size();
  return {data_, strides_, offsets_, size, size};
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Array<T, FirstDimension, RestDimensions...>::const_iterator
Array<T, FirstDimension, RestDimensions...>::begin() const {
  return {data_, strides_, offsets_, domain::Size(), 0};
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Array<T, FirstDimension, RestDimensions...>::const_iterator
Array<T, FirstDimension, RestDimensions...>::end() const {
  constexpr size_t size = domain::Size();
  return {data_, strides_, offsets_, size, size};
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Array<T, FirstDimension, RestDimensions...>::const_iterator
Array<T, FirstDimension, RestDimensions...>::cbegin() const {
  return {data_, strides_, offsets_, domain::Size(), 0};
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Array<T, FirstDimension, RestDimensions...>::const_iterator
Array<T, FirstDimension, RestDimensions...>::cend() const {
  constexpr size_t size = domain::Size();
  return {data_, strides_, offsets_, size, size};
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
constexpr helper::TransposedArray<T, FirstDimension, RestDimensions...>::type
Array<T, FirstDimension, RestDimensions...>::Transpose() const {
  const auto orig_rank = strides_.size();
  const auto rank_offset = orig_rank - domain::Rank();
  std::vector<size_t> reversed_strides(strides_);
  std::reverse(std::next(reversed_strides.begin(), rank_offset),
               reversed_strides.end());
  std::vector<std::vector<size_t>> reversed_offsets(orig_rank);
  std::reverse(std::next(reversed_offsets.begin(), rank_offset),
               reversed_offsets.end());
  return {data_, reversed_strides, reversed_offsets};
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <int... DimAxes>
constexpr Array<
    T, helper::AxisNth<(DimAxes < 0 ? Array<T, FirstDimension,
                                            RestDimensions...>::domain::Rank() +
                                          DimAxes
                                    : DimAxes),
                       FirstDimension, RestDimensions...>::value...>
Array<T, FirstDimension, RestDimensions...>::Transpose() const
  requires(helper::HaveValidAxes<domain::Rank(), DimAxes...>())
{
  const auto orig_rank = strides_.size();
  const auto rank_offset = orig_rank - domain::Rank();
  std::vector<size_t> transposed_strides(orig_rank);
  std::vector<std::vector<size_t>> transposed_offsets(orig_rank);
  std::copy(strides_.begin(), std::next(strides_.begin(), rank_offset),
            transposed_strides.begin());
  std::copy(offsets_.begin(), std::next(offsets_.begin(), rank_offset),
            transposed_offsets.begin());

  std::array<int, sizeof...(DimAxes)> sig_indices{DimAxes...};
  for (int i = 0, sz = std::ssize(sig_indices); i < sz; ++i) {
    const int sig_idx = sig_indices.at(i);
    const size_t norm_index = sig_idx >= 0
                                  ? static_cast<size_t>(sig_idx)
                                  : static_cast<size_t>(orig_rank + sig_idx);
    transposed_strides[i + rank_offset] = strides_.at(norm_index);
    transposed_offsets[i + rank_offset] = offsets_.at(norm_index);
  }
  return {data_, transposed_strides, transposed_offsets};
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <typename U>
Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...>
Array<T, FirstDimension, RestDimensions...>::operator*(const U& scalar) const
  requires(Multipliable<T, U> && (std::copyable<std::common_type_t<T, U>>))
{
  return CompactAndOp(scalar, ArithmeticOps::Multiply);
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <typename U>
Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...>
Array<T, FirstDimension, RestDimensions...>::operator/(const U& scalar) const
  requires(Divisable<T, U> && (std::copyable<std::common_type_t<T, U>>))
{
  return CompactAndOp(scalar, ArithmeticOps::Divide);
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <typename U>
Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...>
Array<T, FirstDimension, RestDimensions...>::operator+(const U& scalar) const
  requires(Addable<T, U> && (std::copyable<std::common_type_t<T, U>>))
{
  return CompactAndOp(scalar, ArithmeticOps::Add);
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <typename U>
Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...>
Array<T, FirstDimension, RestDimensions...>::operator-(const U& scalar) const
  requires(Subtractable<T, U> && (std::copyable<std::common_type_t<T, U>>))
{
  return CompactAndOp(scalar, ArithmeticOps::Subtract);
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <typename U>
Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...>
Array<T, FirstDimension, RestDimensions...>::operator*(
    const Array<U, FirstDimension, RestDimensions...>& rhs)
  requires(Multipliable<T, U> && std::copyable<std::common_type_t<T, U>>)
{
  return CompactAndOp(rhs, ArithmeticOps::Multiply);
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <typename U>
Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...>
Array<T, FirstDimension, RestDimensions...>::operator/(
    const Array<U, FirstDimension, RestDimensions...>& rhs)
  requires(Divisable<T, U> && std::copyable<std::common_type_t<T, U>>)
{
  return CompactAndOp(rhs, ArithmeticOps::Divide);
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <typename U>
Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...>
Array<T, FirstDimension, RestDimensions...>::operator+(
    const Array<U, FirstDimension, RestDimensions...>& rhs)
  requires(Addable<T, U> && std::copyable<std::common_type_t<T, U>>)
{
  return CompactAndOp(rhs, ArithmeticOps::Add);
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <typename U>
Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...>
Array<T, FirstDimension, RestDimensions...>::operator-(
    const Array<U, FirstDimension, RestDimensions...>& rhs)
  requires(Subtractable<T, T> && std::copyable<std::common_type_t<T, U>>)
{
  return CompactAndOp(rhs, ArithmeticOps::Subtract);
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Array<T, FirstDimension, RestDimensions...>&
Array<T, FirstDimension, RestDimensions...>::operator*=(const T& scalar)
  requires Multipliable<T, T>
{
  data_->ScalarOp(begin(), end(), ArithmeticOps::Multiply, scalar);
  return *this;
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Array<T, FirstDimension, RestDimensions...>&
Array<T, FirstDimension, RestDimensions...>::operator/=(const T& scalar)
  requires Divisable<T, T>
{
  data_->ScalarOp(begin(), end(), ArithmeticOps::Divide, scalar);
  return *this;
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Array<T, FirstDimension, RestDimensions...>&
Array<T, FirstDimension, RestDimensions...>::operator+=(const T& scalar)
  requires Addable<T, T>
{
  data_->ScalarOp(begin(), end(), ArithmeticOps::Add, scalar);
  return *this;
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Array<T, FirstDimension, RestDimensions...>&
Array<T, FirstDimension, RestDimensions...>::operator-=(const T& scalar)
  requires Subtractable<T, T>
{
  data_->ScalarOp(begin(), end(), ArithmeticOps::Subtract, scalar);
  return *this;
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Array<T, FirstDimension, RestDimensions...>&
Array<T, FirstDimension, RestDimensions...>::operator*=(
    const Array<T, FirstDimension, RestDimensions...>& rhs)
  requires Multipliable<T, T>
{
  data_->NonScalarOp(rhs.begin(), rhs.end(), begin(), end(),
                     ArithmeticOps::Multiply);
  return *this;
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Array<T, FirstDimension, RestDimensions...>&
Array<T, FirstDimension, RestDimensions...>::operator/=(
    const Array<T, FirstDimension, RestDimensions...>& rhs)
  requires Divisable<T, T>
{
  data_->NonScalarOp(rhs.begin(), rhs.end(), begin(), end(),
                     ArithmeticOps::Divide);
  return *this;
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Array<T, FirstDimension, RestDimensions...>&
Array<T, FirstDimension, RestDimensions...>::operator+=(
    const Array<T, FirstDimension, RestDimensions...>& rhs)
  requires Addable<T, T>
{
  data_->NonScalarOp(rhs.begin(), rhs.end(), begin(), end(),
                     ArithmeticOps::Add);
  return *this;
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Array<T, FirstDimension, RestDimensions...>&
Array<T, FirstDimension, RestDimensions...>::operator-=(
    const Array<T, FirstDimension, RestDimensions...>& rhs)
  requires Subtractable<T, T>
{
  data_->NonScalarOp(rhs.begin(), rhs.end(), begin(), end(),
                     ArithmeticOps::Subtract);
  return *this;
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <typename U>
Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...>
Array<T, FirstDimension, RestDimensions...>::CompactAndOp(
    const U& scalar, const ArithmeticOps op) const {
  using DType = std::common_type_t<T, U>;
  auto new_data = std::make_shared<ArrayData<DType>>(
      data_->AllocType(), domain(), begin(), end(), op, scalar);
  return {new_data, domain::StrideVec(),
          std::vector<std::vector<size_t>>(domain::Rank())};
}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
template <typename U>
Array<std::common_type_t<T, U>, FirstDimension, RestDimensions...>
Array<T, FirstDimension, RestDimensions...>::CompactAndOp(
    const Array<U, FirstDimension, RestDimensions...>& rhs,
    const ArithmeticOps op) const {
  using DType = std::common_type_t<T, U>;
  auto new_data = std::make_shared<ArrayData<DType>>(
      data_->AllocType(), domain(), begin(), end(), rhs.begin(), rhs.end(), op);
  return {new_data, domain::StrideVec(),
          std::vector<std::vector<size_t>>(domain::Rank())};
}

}  // namespace pp1
#endif