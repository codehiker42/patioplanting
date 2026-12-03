#ifndef _PP1_TYPE_H
#define _PP1_TYPE_H

#include <array>
#include <concepts>
#include <iterator>
#include <optional>
#include <stdfloat>
#include <tuple>
#include <type_traits>

#include "domain.h"

namespace pp1 {

struct Types {
  using DefaultRealT = ::std::float32_t;
};

template <typename T, typename U>
concept Multipliable = requires(const T& a, const U& b) {
  { a * b } -> std::same_as<std::common_type_t<T, U>>;
};

template <typename T, typename U>
concept Divisable = requires(const T& a, const U& b) {
  { a / b } -> std::same_as<std::common_type_t<T, U>>;
};

template <typename T, typename U>
concept Addable = requires(const T& a, const U& b) {
  { a + b } -> std::same_as<std::common_type_t<T, U>>;
};

template <typename T, typename U>
concept Subtractable = requires(const T& a, const U& b) {
  { a - b } -> std::same_as<std::common_type_t<T, U>>;
};

template <typename T, typename TupleOrNot>
struct IsTupleForTypeT : std::false_type {};

template <typename T, typename... Args>
struct IsTupleForTypeT<T, std::tuple<Args...>>
    : std::bool_constant<std::constructible_from<T, Args...>> {};

template <class T, class Tuple>
concept TupleForT = IsTupleForTypeT<T, std::remove_cvref_t<Tuple>>::value;

template <class T>
struct IsStdArray : std::false_type {};

template <class T, std::size_t N>
struct IsStdArray<std::array<T, N>> : std::true_type {};

template <typename T, typename OuterArr, typename V, size_t Rank>
class MDInitListIterator {
 public:
  using difference_type = std::ptrdiff_t;
  using value_type = T;
  using iterator_type = T;

  using index_arr_t = std::array<size_t, Rank>;

  MDInitListIterator(const OuterArr& md_arr, const index_arr_t& n_dims,
                     const size_t index, const size_t limit);

  MDInitListIterator(const MDInitListIterator& rhs);

  MDInitListIterator(MDInitListIterator&& rhs);

  MDInitListIterator& operator=(const MDInitListIterator& rhs);

  MDInitListIterator& operator=(MDInitListIterator&& rhs);

  constexpr value_type operator*() const noexcept;

  constexpr MDInitListIterator& operator++() noexcept;
  constexpr MDInitListIterator operator++(int) noexcept;

  constexpr bool operator==(const MDInitListIterator& rhs) const noexcept;

  template <typename Arr>
    requires IsStdArray<std::remove_cvref_t<Arr>>::value &&
             (!IsStdArray<std::remove_cvref_t<typename Arr::value_type>>::value)
  constexpr decltype(auto) get(const Arr& arr, const index_arr_t& indices,
                               size_t level) const noexcept;

  template <typename Arr>
    requires IsStdArray<std::remove_cvref_t<Arr>>::value &&
             IsStdArray<std::remove_cvref_t<typename Arr::value_type>>::value
  constexpr decltype(auto) get(const Arr& arr, const index_arr_t& indices,
                               size_t level) const noexcept;

 private:
  const OuterArr& md_arr_;
  const std::array<size_t, Rank>& n_dims_;
  const size_t limit_;
  size_t index_{0};
};

template <typename T, typename OuterArr, typename V, size_t Rank>
MDInitListIterator<T, OuterArr, V, Rank>::MDInitListIterator(
    const OuterArr& md_arr, const index_arr_t& n_dims, const size_t index,
    const size_t limit)
    : md_arr_(md_arr), n_dims_(n_dims), index_(index), limit_(limit) {}

template <typename T, typename OuterArr, typename V, size_t Rank>
MDInitListIterator<T, OuterArr, V, Rank>::MDInitListIterator(
    const MDInitListIterator& rhs)
    : md_arr_(rhs.md_arr_),
      n_dims_(rhs.n_dims_),
      limit_(rhs.limit_),
      index_(rhs.index_) {}

template <typename T, typename OuterArr, typename V, size_t Rank>
MDInitListIterator<T, OuterArr, V, Rank>::MDInitListIterator(
    MDInitListIterator&& rhs)
    : md_arr_(rhs.md_arr_),
      n_dims_(rhs.n_dims_),
      limit_(rhs.limit_),
      index_(rhs.index_) {}

template <typename T, typename OuterArr, typename V, size_t Rank>
MDInitListIterator<T, OuterArr, V, Rank>&
MDInitListIterator<T, OuterArr, V, Rank>::operator=(
    const MDInitListIterator& rhs) {
  index_ = rhs.index_;
  return *this;
}

template <typename T, typename OuterArr, typename V, size_t Rank>
MDInitListIterator<T, OuterArr, V, Rank>&
MDInitListIterator<T, OuterArr, V, Rank>::operator=(MDInitListIterator&& rhs) {
  index_ = rhs.index_;
  return *this;
}

template <typename T, typename OuterArr, typename V, size_t Rank>
template <typename Arr>
  requires IsStdArray<std::remove_cvref_t<Arr>>::value &&
           (!IsStdArray<std::remove_cvref_t<typename Arr::value_type>>::value)

constexpr decltype(auto) MDInitListIterator<T, OuterArr, V, Rank>::get(
    const Arr& arr, const index_arr_t& indices, size_t level) const noexcept {
  return arr.at(indices.at(level));
}

template <typename T, typename OuterArr, typename V, size_t Rank>
template <typename Arr>
  requires IsStdArray<std::remove_cvref_t<Arr>>::value &&
           IsStdArray<std::remove_cvref_t<typename Arr::value_type>>::value
constexpr decltype(auto) MDInitListIterator<T, OuterArr, V, Rank>::get(
    const Arr& arr, const index_arr_t& indices, size_t level) const noexcept {
  return get(arr.at(indices.at(level)), indices, level + 1);
}

template <typename T, typename OuterArr, typename V, size_t Rank>
constexpr MDInitListIterator<T, OuterArr, V, Rank>::value_type
MDInitListIterator<T, OuterArr, V, Rank>::operator*() const noexcept {
  // undefined behaviour for *end()
  index_arr_t indices{0};
  size_t index_copy = index_;

  for (size_t i = 0; i < indices.size() && index_copy != 0; ++i) {
    indices[i] = index_copy / n_dims_.at(i);
    index_copy %= n_dims_.at(i);
  }

  return static_cast<value_type>(get(md_arr_, indices, 0));
}

template <typename T, typename OuterArr, typename V, size_t Rank>
constexpr MDInitListIterator<T, OuterArr, V, Rank>&
MDInitListIterator<T, OuterArr, V, Rank>::operator++() noexcept {
  if (index_ < limit_) {
    ++index_;
  }
  return *this;
}

template <typename T, typename OuterArr, typename V, size_t Rank>
constexpr MDInitListIterator<T, OuterArr, V, Rank>
MDInitListIterator<T, OuterArr, V, Rank>::operator++(int) noexcept {
  auto ret = *this;
  this->operator++();
  return ret;
}

template <typename T, typename OuterArr, typename V, size_t Rank>
constexpr bool MDInitListIterator<T, OuterArr, V, Rank>::operator==(
    const MDInitListIterator& rhs) const noexcept {
  return index_ == rhs.index_;
}

template <typename T, typename U, typename V, size_t FirstDimension,
          size_t... RestDimensions>
class MDInitList {
 public:
  using iterator_category = std::input_iterator_tag;
  using value_type = T;
  using first_elem_type = U;
  using elem_type = V;
  using domain = Domain<FirstDimension, RestDimensions...>;
  using outer_array_t = U;
  using iterator = MDInitListIterator<T, outer_array_t, V, domain::Rank()>;

  MDInitList(const outer_array_t& md_arr);

  iterator begin() const noexcept;
  iterator end() const noexcept;

 private:
  const outer_array_t& md_arr_;
  const std::array<size_t, domain::Rank()> n_dims_;
};

template <typename T, typename U, typename V, size_t FirstDimension,
          size_t... RestDimensions>
MDInitList<T, U, V, FirstDimension, RestDimensions...>::MDInitList(
    const outer_array_t& md_arr)
    : md_arr_(md_arr), n_dims_(domain::Strides()) {}

template <typename T, typename U, typename V, size_t FirstDimension,
          size_t... RestDimensions>

MDInitList<T, U, V, FirstDimension, RestDimensions...>::iterator
MDInitList<T, U, V, FirstDimension, RestDimensions...>::begin() const noexcept {
  return iterator(md_arr_, n_dims_, 0, domain::Size());
}

template <typename T, typename U, typename V, size_t FirstDimension,
          size_t... RestDimensions>
MDInitList<T, U, V, FirstDimension, RestDimensions...>::iterator
MDInitList<T, U, V, FirstDimension, RestDimensions...>::end() const noexcept {
  return iterator(md_arr_, n_dims_, domain::Size(), domain::Size());
}

template <typename, typename, typename, size_t...>
struct MDInitListHelper;

template <typename T, typename U, typename V, size_t N, size_t... Dims>
  requires std::is_convertible_v<V, T> &&
           (!IsStdArray<std::remove_cvref_t<V>>::value)
struct MDInitListHelper<T, U, std::array<V, N>, Dims...> {
  using mdlist_type = MDInitList<T, U, V, Dims..., N>;
};

template <typename T, typename U, typename V, size_t N, size_t... Dims>
  requires IsStdArray<std::remove_cvref_t<V>>::value
struct MDInitListHelper<T, U, std::array<V, N>, Dims...> {
  using mdlist_type =
      typename MDInitListHelper<T, U, V, Dims..., N>::mdlist_type;
};

template <typename>
struct IsMDInitList : std::false_type {};

template <class T, class U, class V, std::size_t FirstDimension,
          std::size_t... RestDimensions>
struct IsMDInitList<MDInitList<T, U, V, FirstDimension, RestDimensions...>>
    : std::true_type {};

template <typename T, size_t FirstDimension, size_t... RestDimensions>
struct Seq {
 public:
  using type = T;
  using domain = Domain<FirstDimension, RestDimensions...>;

  explicit Seq();

  explicit Seq(T start);

  explicit Seq(T start, T stop);

  Seq& By(T by_);

  const T start_;
  const std::optional<T> stop_;
  const std::optional<T> by_;
};

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Seq<T, FirstDimension, RestDimensions...>::Seq() : start_(T()) {}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Seq<T, FirstDimension, RestDimensions...>::Seq(T start)
    : start_(std::move(start)) {}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Seq<T, FirstDimension, RestDimensions...>::Seq(T start, T stop)
    : start_(std::move(start)), stop_(std::move(stop)) {}

template <typename T, size_t FirstDimension, size_t... RestDimensions>
Seq<T, FirstDimension, RestDimensions...>&
Seq<T, FirstDimension, RestDimensions...>::By(T by) {
  by_ = by;
  return *this;
}

template <typename>
struct IsSeq : std::false_type {};

template <typename T, size_t FirstDimension, size_t... RestDimensions>
struct IsSeq<Seq<T, FirstDimension, RestDimensions...>> : std::true_type {};

}  // namespace pp1
#endif
