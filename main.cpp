#include <functional>
#include <ios>
#include <iostream>
#include <istream>
#include <optional>

#if __cplusplus < 202002L
namespace std {
template <class T>
using remove_cvref_t = std::remove_cv_t<std::remove_reference_t<T>>;
};

#endif

template <class Fn> struct ResultType;

template <class Ret, class... Args> struct ResultType<Ret(Args...)> {
  using type = Ret;
};

template <class Fn> struct IsFunctionType {
  static constexpr bool value =
      !std::is_const_v<const Fn> && !std::is_reference_v<Fn>;
};

template <class...> struct void_t {};

template <bool B, class Type> struct EnableIf {};

template <class Type> struct EnableIf<true, Type> {
  using type = Type;
};

template <class Type> struct IsFunctionContainer {
  static constexpr bool value = false;
};

template <class Fn> struct FirstArgumentImpl;

template <class Ret, class FirstArg, class... Args>
struct FirstArgumentImpl<Ret(FirstArg, Args...)> {
  using type = FirstArg;
};

template <class Ret, class... Args>
struct FirstArgumentImpl<std::function<Ret(Args...)>> {
  using type = typename FirstArgumentImpl<Ret(Args...)>::type;
};

template <class Ret, class... Args> struct FirstArgumentImpl<Ret (*)(Args...)> {
  using type = typename FirstArgumentImpl<Ret(Args...)>::type;
};

template <class Fn> struct FirstArgumentImpl {
  using type = typename FirstArgumentImpl<decltype(&Fn::operator())>::type;
};

template <class Ret, class... Args>
struct IsFunctionContainer<std::function<Ret(Args...)>> {
  static constexpr bool value = true;
};

// First argument
// - Function pointers
// - Lambdas (decay)
// - operator() on objects

template <class Fn, typename = void> struct FirstArgument {
  using type = typename FirstArgumentImpl<std::decay_t<Fn>>::type;
};

template <class Ret, class C, class... Args>
struct FirstArgumentImpl<Ret (C::*)(Args...)> {
  using type = typename FirstArgumentImpl<Ret(Args...)>::type;
};

template <class Ret, class C, class... Args>
struct FirstArgumentImpl<Ret (C::*)(Args...) const> {
  using type = typename FirstArgumentImpl<Ret(Args...)>::type;
};

template <class F> struct ReturnTypeImpl {
  using type = typename ReturnTypeImpl<decltype(&F::operator())>::type;
};

template <class Ret, class... Args> struct ReturnTypeImpl<Ret(Args...)> {
  using type = Ret;
};

template <class Ret, class... Args> struct ReturnTypeImpl<Ret (*)(Args...)> {
  using type = typename ReturnTypeImpl<Ret(Args...)>::type;
};

template <class Ret, class C, class... Args>
struct ReturnTypeImpl<Ret (C::*)(Args...)> {
  using type = typename ReturnTypeImpl<Ret(Args...)>::type;
};

template <class Ret, class C, class... Args>
struct ReturnTypeImpl<Ret (C::*)(Args...) const> {
  using type = typename ReturnTypeImpl<Ret(Args...)>::type;
};

template <class Fn> struct ArgumentCount {
  using Stripped = std::remove_cvref_t<Fn>;
  static constexpr std::size_t value =
      ArgumentCount<decltype(&Stripped::operator())>::value;
};

template <class Ret, class... Args> struct ArgumentCount<Ret(Args...)> {
  static constexpr std::size_t value = sizeof...(Args);
};

template <class Ret, class... Args> struct ArgumentCount<Ret (*)(Args...)> {
  static constexpr std::size_t value = sizeof...(Args);
};

template <class Ret, class C, class... Args>
struct ArgumentCount<Ret (C::*)(Args...)> {
  static constexpr std::size_t value = sizeof...(Args);
};

template <class Ret, class C, class... Args>
struct ArgumentCount<Ret (C::*)(Args...) const> {
  static constexpr std::size_t value = sizeof...(Args);
};

template <class Invokable> struct ReturnType {
  using Stripped = std::remove_cvref_t<Invokable>;
  using type = typename ReturnType<decltype(&Stripped::operator())>::type;
};

template <class Ret, class... Args> struct ReturnType<Ret(Args...)> {
  using type = Ret;
};

template <class Ret, class... Args> struct ReturnType<Ret (*)(Args...)> {
  using type = Ret;
};

template <class Ret, class C, class... Args>
struct ReturnType<Ret (C::*)(Args...)> {
  using type = Ret;
};

template <class Ret, class C, class... Args>
struct ReturnType<Ret (C::*)(Args...) const> {
  using type = Ret;
};

template <class T, class Func>
struct TakesSingleArgumentOfUnderlyingType
    : std::conditional_t<
          ArgumentCount<Func>::value == 1 &&
              std::is_same<
                  std::remove_cvref_t<typename FirstArgument<Func>::type>,
                  T>::value,
          std::true_type, std::false_type> {};

template <class T> struct OptionalContainedType;

// template <class Fn>
// struct FirstArgument<Fn, decltype(&Fn::operator())> {
//
// };

// template <class Fn>
// typename FirstArgument<Fn>::type first_argument_type(Fn &&fn);

/// Monadic optional
template <class T> struct MonadicOptional : public std::optional<T> {
  using Base = std::optional<T>;
  using Base::optional;
  using Base::operator=;

  MonadicOptional(std::optional<T> &&other)
      : Base::optional{std::move(other)} {}

  template <class Fn>
  typename EnableIf<
      TakesSingleArgumentOfUnderlyingType<T, Fn>::value,
      MonadicOptional<T>>::type
  and_then(Fn &&fn) {
    if (this->has_value()) {
      std::cout << this->value() << "\n";
      return MonadicOptional{std::move(std::forward<Fn>(fn)(this->value()))};
    } else {
      return MonadicOptional{std::nullopt};
    }
  };

    // Other requirements.
    // Fn returns a non-reference type.

  template <class Fn>
  typename EnableIf<
      TakesSingleArgumentOfUnderlyingType<T, Fn>::value,
      MonadicOptional<typename ReturnType<Fn>::type>>::type
  transform(Fn &&fn) {
    using ReturnType = typename ReturnType<Fn>::type;

    if (this->has_value()) {
      std::cout << this->value() << "\n";
      return MonadicOptional<ReturnType>{std::move(std::forward<Fn>(fn)(this->value()))};
    } else {
      return MonadicOptional<ReturnType>{std::nullopt};
    }
  }
};


struct Functor {
  int y = 2;
  std::optional<int> operator()(int &z) { return z * y; };
};

int main([[maybe_unused]] int argc, [[maybe_unused]] char *argv[]) {
  Functor s{};
  auto pureLambda = [](int z) { return std::optional{z * 3}; };
  auto statefulLambda = [&pureLambda](int &y) {
    return std::optional{y * pureLambda(y).value()};
  };
  std::function<std::optional<double>(int &x)> ss = statefulLambda;
  std::cout.precision(5);
  std::cout << std::fixed;

  MonadicOptional<int> x{3};
  auto y = x.and_then([](int &y) -> std::optional<int> {
                  return y + 4;
                })
                   .and_then(pureLambda)
                   .and_then(statefulLambda)
                   .and_then(pureLambda)
                   .and_then(s)
                   .transform([](int y) -> double {
                     return static_cast<double>(y) + 3.14;
                   }); // 7395.14

    std::cout << y.value() << "\n";


  return 0;
}
