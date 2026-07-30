// This code is licensed under the MIT License.
// Please see the LICENSE file in the root of the repository for the full license text.
// Copyright (c) 2026 Konvt
#ifndef MCO_ALL
#define MCO_ALL

#ifdef MCO_DEBUG
# if defined( __GNUC__ )
#  define MCO_FORCEINLINE [[gnu::noinline]]
# elif defined( _MSC_VER )
#  define MCO_FORCEINLINE [[msvc::noinline]]
# else
#  define MCO_FORCEINLINE
# endif
#else
# if defined( __GNUC__ )
#  define MCO_FORCEINLINE [[gnu::always_inline]] inline
# elif defined( _MSC_VER )
#  define MCO_FORCEINLINE [[msvc::forceinline]]
# else
#  define MCO_FORCEINLINE inline
# endif
#endif

#include <exception>
#include <functional>
#include <ranges>
#include <tuple>
#include <type_traits>
#include <utility>

namespace mco {
  namespace details::traits {
    template<typename Fn, typename... Args>
    concept Bindable = std::invocable<Fn, Args...> || std::invocable<const Fn, const Args...>
                    || std::invocable<Fn&, Args...> || std::invocable<const Fn&, const Args...>;

    template<typename To, typename Fn, typename... Args>
    concept BorrowBindableTo =
      std::is_invocable_r_v<To, Fn, Args&...> || std::is_invocable_r_v<To, const Fn, const Args&...>
      || std::is_invocable_r_v<To, Fn&, Args&...> || std::is_invocable_r_v<To, const Fn&, const Args&...>;

    template<typename Fn, typename... Args>
    concept TransparentBindable = std::invocable<Fn, Args...> || std::invocable<const Fn, const Args...>
                               || std::invocable<Fn&, Args&...> || std::invocable<const Fn&, const Args&...>;

    template<typename To, typename Fn, typename... Args>
    concept TransparentBindableTo =
      std::is_invocable_r_v<To, Fn, Args...> || std::is_invocable_r_v<To, const Fn, const Args...>
      || std::is_invocable_r_v<To, Fn&, Args&...> || std::is_invocable_r_v<To, const Fn&, const Args&...>;

    template<typename Proj, typename Range>
    concept Projectionable = ( std::invocable<Proj, std::ranges::range_reference_t<Range>>
                               || std::invocable<const Proj, std::ranges::range_reference_t<const Range>>
                               || std::invocable<Proj&, std::ranges::range_reference_t<Range&>>
                               || std::invocable<const Proj&, std::ranges::range_reference_t<const Range&>> );

    template<typename T>
    using Materialize_t = std::conditional_t<std::is_lvalue_reference_v<T>, T, std::remove_cvref_t<T>>;
  } // namespace details::traits

  template<typename Derived>
  struct Monoid {
#define MCO_BINARY_OPERATOR( Operator )                                                            \
  template<typename LeftMost, typename RightMost>                                                  \
    requires std::is_base_of_v<Derived, std::decay_t<LeftMost>>                                    \
  friend constexpr decltype( auto ) operator Operator( LeftMost&& loperand, RightMost&& roperand ) \
  {                                                                                                \
    return std::forward<LeftMost>( loperand )                                                      \
      .l_mappend(                                                                                  \
        []<typename L, typename R>( L&& l, R&& r ) static constexpr -> decltype( auto ) {          \
          return std::forward<L>( l ) Operator std::forward<R>( r );                               \
        },                                                                                         \
        std::forward<RightMost>( roperand ) );                                                     \
  }                                                                                                \
  template<typename LeftMost, typename RightMost>                                                  \
    requires( std::is_base_of_v<Derived, std::decay_t<RightMost>>                                  \
              && !std::is_same_v<std::decay_t<LeftMost>, std::decay_t<RightMost>> )                \
  friend constexpr decltype( auto ) operator Operator( LeftMost&& loperand, RightMost&& roperand ) \
  {                                                                                                \
    return std::forward<RightMost>( roperand )                                                     \
      .r_mappend(                                                                                  \
        []<typename L, typename R>( L&& l, R&& r ) static constexpr -> decltype( auto ) {          \
          return std::forward<L>( l ) Operator std::forward<R>( r );                               \
        },                                                                                         \
        std::forward<LeftMost>( loperand ) );                                                      \
  }

    MCO_BINARY_OPERATOR( +);
    MCO_BINARY_OPERATOR( -);
    MCO_BINARY_OPERATOR( * );
    MCO_BINARY_OPERATOR( / );
    MCO_BINARY_OPERATOR( % );
    MCO_BINARY_OPERATOR( ^);
    MCO_BINARY_OPERATOR( & );
    MCO_BINARY_OPERATOR( | );
    MCO_BINARY_OPERATOR( << );
    MCO_BINARY_OPERATOR( >> );
    MCO_BINARY_OPERATOR( += );
    MCO_BINARY_OPERATOR( -= );
    MCO_BINARY_OPERATOR( *= );
    MCO_BINARY_OPERATOR( /= );
    MCO_BINARY_OPERATOR( %= );
    MCO_BINARY_OPERATOR( &= );
    MCO_BINARY_OPERATOR( |= );
    MCO_BINARY_OPERATOR( ^= );
    MCO_BINARY_OPERATOR( >>= );
    MCO_BINARY_OPERATOR( <<= );

#ifndef MCO_NO_EXTRA_OPERATOR
    /// NOTE: special operators:
    MCO_BINARY_OPERATOR( && );
    MCO_BINARY_OPERATOR( || );

    MCO_BINARY_OPERATOR( < );
    MCO_BINARY_OPERATOR( > );
    MCO_BINARY_OPERATOR( <= );
    MCO_BINARY_OPERATOR( >= );
    MCO_BINARY_OPERATOR( == );
    MCO_BINARY_OPERATOR( != );
    MCO_BINARY_OPERATOR( <=> );

    MCO_BINARY_OPERATOR(->*);
# define MCO_COMMA ,
    MCO_BINARY_OPERATOR( MCO_COMMA );
# undef MCO_COMMA
#endif

#undef MCO_BINARY_OPERATOR
  };

  //////////////////////////////////////////////////

  template<template<typename...> class Comb, typename... Captures>
  struct Currying;

  //////////////////////////////////////////////////

  template<typename Action, typename... Args>
  struct Lift : public Monoid<Lift<Action, Args...>> {
    static_assert( !( std::is_rvalue_reference_v<Action> || ( std::is_rvalue_reference_v<Args> || ... ) ) );

    [[no_unique_address]] Action action;
    [[no_unique_address]] std::tuple<Args...> argument;

    template<typename Self, typename Eff, typename L>
    MCO_FORCEINLINE constexpr decltype( auto ) r_mappend( this Self&& self, Eff&& effect, L&& loperand )
    {
      return std::apply(
        [&]<typename... Params>( Params&&... args ) constexpr -> decltype( auto ) {
          return std::invoke(
            std::forward<Eff>( effect ),
            std::forward<L>( loperand ),
            std::invoke( std::forward<Self>( self ).action, std::forward<Params>( args )... ) );
        },
        std::forward_like<Self>( self.argument ) );
    }
  };

  template<typename Act>
  struct Currying<Lift, Act> {
    static_assert( !std::is_rvalue_reference_v<Act> );

    std::tuple<Act> capture;

    template<typename Self, typename... Args>
      requires details::traits::TransparentBindable<Act, Args...>
    [[nodiscard]] MCO_FORCEINLINE constexpr Lift<Act, Args...> operator()( this Self&& self, Args&&... args )
    { return { {}, std::get<0>( std::forward<Self>( self ).capture ), { std::forward<Args>( args )... } }; }
  };

  // Curry the callable objects.
  template<typename Action>
  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Lift, Action> lift( Action&& action )
  { return { { std::forward<Action>( action ) } }; }
  // Pack a callable object and its arguments into a free monoid awaiting combination with an interpreter.
  template<typename Action, typename... Args>
    requires details::traits::TransparentBindable<Action, Args...>
  [[nodiscard]] MCO_FORCEINLINE constexpr Lift<Action, Args...> lift( Action&& action, Args&&... args )
  { return { {}, std::forward<Action>( action ), { std::forward<Args>( args )... } }; }

  // Package a nullary callable object into a free monoid.
  template<typename Action>
  // Since the parameterless version of `operator()` may only be available in specific contexts
  // due to different reference qualifiers,
  // and using `std::invocable` with `||` to enumerate all cases for overload constraints would result in
  // behavior that is both too permissive and too strict,
  // we are forced to provide a separate `pure` function to support explicitly constructing a callable Lift
  // without arguments.
  // Of course, one could also achieve the same result by currying via the first overload of `lift`
  // and immediately applying it.
  [[nodiscard]] MCO_FORCEINLINE constexpr Lift<Action> pure( Action&& action )
  { return { {}, std::forward<Action>( action ), {} }; }

  //////////////////////////////////////////////////

  template<typename Separator, typename... Emissions>
  struct Join : public Monoid<Join<Separator, Emissions...>> {
    static_assert( !( std::is_rvalue_reference_v<Separator>
                      || ( std::is_rvalue_reference_v<Emissions> || ... ) ) );

    [[no_unique_address]] Separator separator;
    [[no_unique_address]] std::tuple<Emissions...> emission;

  private:
    template<std::size_t I, typename Self, typename Eff, typename L>
    constexpr decltype( auto ) fold( this Self&& self, Eff&& effect, L&& loperand )
    {
      static_assert( I < sizeof...( Emissions ) );
      using Result =
        std::invoke_result_t<Eff, L, decltype( ( std::get<I>( std::forward<Self>( self ).emission ) ) )>;
      if constexpr ( I + 1 < sizeof...( Emissions ) ) {
        using SideResult = std::invoke_result_t<Eff, L, decltype( ( std::forward<Self>( self ).separator ) )>;
        if constexpr ( requires { typename std::common_reference_t<L, SideResult, Result>; } ) {
          using CommonResult = details::traits::Materialize_t<std::common_reference_t<L, SideResult, Result>>;
          CommonResult result = std::invoke( std::forward<Eff>( effect ),
                                             loperand,
                                             std::get<I>( std::forward<Self>( self ).emission ) );
          if constexpr ( std::is_lvalue_reference_v<CommonResult> )
            std::invoke( std::forward<Eff>( effect ), result, std::forward<Self>( self ).separator );
          else
            result = std::invoke( std::forward<Eff>( effect ),
                                  std::move( result ),
                                  std::forward<Self>( self ).separator );
          return std::forward<Self>( self ).template fold<I + 1>( std::forward<Eff>( effect ),
                                                                  std::forward<L>( loperand ),
                                                                  std::forward<CommonResult>( result ) );
        } else if constexpr ( std::common_reference_with<L, Result> ) {
          using CommonResult  = details::traits::Materialize_t<std::common_reference_t<L, Result>>;
          CommonResult result = std::invoke( std::forward<Eff>( effect ),
                                             loperand,
                                             std::get<I>( std::forward<Self>( self ).emission ) );
          std::invoke( std::forward<Eff>( effect ), result, std::forward<Self>( self ).separator );
          return std::forward<Self>( self ).template fold<I + 1>( std::forward<Eff>( effect ),
                                                                  std::forward<L>( loperand ),
                                                                  std::forward<CommonResult>( result ) );
        } else if constexpr ( std::is_void_v<Result> ) {
          std::invoke( std::forward<Eff>( effect ),
                       loperand,
                       std::get<I>( std::forward<Self>( self ).emission ) );
          // The return value of the separator is inevitably discarded when it is last combined with emission,
          // so we do not pass through its return value.
          std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).separator );
          return std::forward<Self>( self ).template fold<I + 1>( std::forward<Eff>( effect ),
                                                                  std::forward<L>( loperand ) );
        } else {
          using CommonResult  = details::traits::Materialize_t<Result>;
          CommonResult result = std::invoke( std::forward<Eff>( effect ),
                                             loperand,
                                             std::get<I>( std::forward<Self>( self ).emission ) );
          std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).separator );
          return std::forward<Self>( self ).template fold<I + 1>( std::forward<Eff>( effect ),
                                                                  std::forward<L>( loperand ),
                                                                  std::forward<CommonResult>( result ) );
        }
      } else
        return std::invoke( std::forward<Eff>( effect ),
                            std::forward<L>( loperand ),
                            std::get<I>( std::forward<Self>( self ).emission ) );
    }
    template<std::size_t I, typename Self, typename Eff, typename L, typename R>
    constexpr decltype( auto ) fold( this Self&& self, Eff&& effect, L&& loperand, R&& last_result )
    {
      static_assert( I < sizeof...( Emissions ) );
      using Result =
        std::invoke_result_t<Eff, L, decltype( ( std::get<I>( std::forward<Self>( self ).emission ) ) )>;
      if constexpr ( I + 1 < sizeof...( Emissions ) ) {
        using SideResult = std::invoke_result_t<Eff, L, decltype( ( std::forward<Self>( self ).separator ) )>;
        if constexpr ( requires { typename std::common_reference_t<L, SideResult, R, Result>; } ) {
          using CommonResult =
            details::traits::Materialize_t<std::common_reference_t<L, SideResult, R, Result>>;
          CommonResult result = std::invoke( std::forward<Eff>( effect ),
                                             std::forward<R>( last_result ),
                                             std::get<I>( std::forward<Self>( self ).emission ) );
          if constexpr ( std::is_lvalue_reference_v<CommonResult> ) {
            std::invoke( std::forward<Eff>( effect ), result, std::forward<Self>( self ).separator );
            return std::forward<Self>( self ).template fold<I + 1>( std::forward<Eff>( effect ),
                                                                    std::forward<L>( loperand ),
                                                                    result );
          } else {
            result = std::invoke( std::forward<Eff>( effect ),
                                  std::move( result ),
                                  std::forward<Self>( self ).separator );
            return std::forward<Self>( self ).template fold<I + 1>( std::forward<Eff>( effect ),
                                                                    std::forward<L>( loperand ),
                                                                    std::move( result ) );
          }
        } else if constexpr ( std::common_reference_with<L, R> ) {
          // pass the last_result as the loperand
          using NewResult =
            std::invoke_result_t<Eff, R, decltype( ( std::get<I>( std::forward<Self>( self ).emission ) ) )>;
          if constexpr ( requires { typename std::common_reference_t<L, SideResult, NewResult>; } ) {
            using CommonResult =
              details::traits::Materialize_t<std::common_reference_t<L, SideResult, NewResult>>;
            CommonResult result = std::invoke( std::forward<Eff>( effect ),
                                               std::forward<R>( last_result ),
                                               std::get<I>( std::forward<Self>( self ).emission ) );
            if constexpr ( std::is_lvalue_reference_v<CommonResult> )
              std::invoke( std::forward<Eff>( effect ), result, std::forward<Self>( self ).separator );
            else
              result = std::invoke( std::forward<Eff>( effect ),
                                    std::move( result ),
                                    std::forward<Self>( self ).separator );
            return std::forward<Self>( self ).template fold<I + 1>( std::forward<Eff>( effect ),
                                                                    std::forward<L>( loperand ),
                                                                    std::forward<CommonResult>( result ) );
          } else if constexpr ( std::common_reference_with<L, NewResult> ) {
            using CommonResult  = details::traits::Materialize_t<std::common_reference_t<L, NewResult>>;
            CommonResult result = std::invoke( std::forward<Eff>( effect ),
                                               std::forward<R>( last_result ),
                                               std::get<I>( std::forward<Self>( self ).emission ) );
            std::invoke( std::forward<Eff>( effect ), result, std::forward<Self>( self ).separator );
            return std::forward<Self>( self ).template fold<I + 1>( std::forward<Eff>( effect ),
                                                                    std::forward<L>( loperand ),
                                                                    std::forward<CommonResult>( result ) );
          } else if constexpr ( std::is_void_v<NewResult> ) {
            std::invoke( std::forward<Eff>( effect ),
                         std::forward<R>( last_result ),
                         std::get<I>( std::forward<Self>( self ).emission ) );
            std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).separator );
            return std::forward<Self>( self ).template fold<I + 1>( std::forward<Eff>( effect ),
                                                                    std::forward<L>( loperand ) );
          } else {
            using CommonResult  = details::traits::Materialize_t<NewResult>;
            CommonResult result = std::invoke( std::forward<Eff>( effect ),
                                               std::forward<R>( last_result ),
                                               std::get<I>( std::forward<Self>( self ).emission ) );
            std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).separator );
            return std::forward<Self>( self ).template fold<I + 1>( std::forward<Eff>( effect ),
                                                                    std::forward<L>( loperand ),
                                                                    std::forward<CommonResult>( result ) );
          }
        } else if constexpr ( requires { typename std::common_reference_t<L, SideResult, Result>; } ) {
          using CommonResult = details::traits::Materialize_t<std::common_reference_t<L, SideResult, Result>>;
          CommonResult result = std::invoke( std::forward<Eff>( effect ),
                                             loperand,
                                             std::get<I>( std::forward<Self>( self ).emission ) );
          if constexpr ( std::is_lvalue_reference_v<CommonResult> )
            std::invoke( std::forward<Eff>( effect ), result, std::forward<Self>( self ).separator );
          else
            result = std::invoke( std::forward<Eff>( effect ),
                                  std::move( result ),
                                  std::forward<Self>( self ).separator );
          return std::forward<Self>( self ).template fold<I + 1>( std::forward<Eff>( effect ),
                                                                  std::forward<L>( loperand ),
                                                                  std::forward<CommonResult>( result ) );
        } else if constexpr ( std::common_reference_with<L, Result> ) {
          using CommonResult  = details::traits::Materialize_t<std::common_reference_t<L, Result>>;
          CommonResult result = std::invoke( std::forward<Eff>( effect ),
                                             loperand,
                                             std::get<I>( std::forward<Self>( self ).emission ) );
          std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).separator );
          return std::forward<Self>( self ).template fold<I + 1>( std::forward<Eff>( effect ),
                                                                  std::forward<L>( loperand ),
                                                                  std::forward<CommonResult>( result ) );
        } else if constexpr ( std::is_void_v<Result> ) {
          std::invoke( std::forward<Eff>( effect ),
                       loperand,
                       std::get<I>( std::forward<Self>( self ).emission ) );
          std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).separator );
          return std::forward<Self>( self ).template fold<I + 1>( std::forward<Eff>( effect ),
                                                                  std::forward<L>( loperand ) );
        } else {
          using CommonResult  = details::traits::Materialize_t<Result>;
          CommonResult result = std::invoke( std::forward<Eff>( effect ),
                                             loperand,
                                             std::get<I>( std::forward<Self>( self ).emission ) );
          std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).separator );
          return std::forward<Self>( self ).template fold<I + 1>( std::forward<Eff>( effect ),
                                                                  std::forward<L>( loperand ),
                                                                  std::forward<CommonResult>( result ) );
        }
      } else if constexpr ( std::common_reference_with<L, R> )
        return std::invoke( std::forward<Eff>( effect ),
                            std::forward<R>( last_result ),
                            std::get<I>( std::forward<Self>( self ).emission ) );
      else
        return std::invoke( std::forward<Eff>( effect ),
                            std::forward<L>( loperand ),
                            std::get<I>( std::forward<Self>( self ).emission ) );
    }

  public:
    template<typename Self, typename Eff, typename L>
    MCO_FORCEINLINE constexpr decltype( auto ) r_mappend( this Self&& self, Eff&& effect, L&& loperand )
    {
      static_assert( sizeof...( Emissions ) > 0 );
      return std::forward<Self>( self ).template fold<0>( std::forward<Eff>( effect ),
                                                          std::forward<L>( loperand ) );
    }
  };

  template<typename Sep>
  struct Currying<Join, Sep> {
    static_assert( !std::is_rvalue_reference_v<Sep> );

    std::tuple<Sep> capture;

    template<typename Self, typename Emission, typename... Emissions>
    [[nodiscard]] MCO_FORCEINLINE constexpr Join<Sep, Emission, Emissions...>
      operator()( this Self&& self, Emission&& emission, Emissions&&... emissions )
    {
      return {
        {},
        std::get<0>( std::forward<Self>( self ).capture ),
        { std::forward<Emission>( emission ), std::forward<Emissions>( emissions )... }
      };
    }
  };

  template<typename Separator>
  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Join, Separator> join( Separator&& separator )
  { return { { std::forward<Separator>( separator ) } }; }
  template<typename Separator, typename Emission, typename... Emissions>
  [[nodiscard]] MCO_FORCEINLINE constexpr Join<Separator, Emission, Emissions...>
    join( Separator&& separator, Emission&& emission, Emissions&&... emissions )
  {
    return {
      {},
      std::forward<Separator>( separator ),
      { std::forward<Emission>( emission ), std::forward<Emissions>( emissions )... }
    };
  }

  //////////////////////////////////////////////////

  // Identity elements for Join form a Cartesian product with all Join<Separator, ...> types,
  // which means for any Sep and Separator, Join<Sep> is the identity element for Join<Separator, ...>.
  template<typename Sep>
  struct Join<Sep> : public Monoid<Join<Sep>> {
    [[no_unique_address]] std::tuple<> emission;

    constexpr Join() = default;
    template<typename Sp>
    // To make the construction operation the same as Join<Separator, ...>
    constexpr Join( Monoid<Join>, Sp&& ) noexcept
    {}

    template<typename Eff, typename L>
    MCO_FORCEINLINE constexpr decltype( auto ) l_mappend( Eff&&, L&& loperand ) const noexcept
    {
      if constexpr ( std::is_lvalue_reference_v<L> )
        return loperand;
      else
        // Prevent self-assignment when passing id. to a separator (i.e. Intercalate) or something.
        return std::decay_t<L>( std::move( loperand ) );
    }
    template<typename Eff, typename R>
    MCO_FORCEINLINE constexpr decltype( auto ) r_mappend( Eff&&, R&& roperand ) const noexcept
    {
      if constexpr ( std::is_lvalue_reference_v<R> )
        return roperand;
      else
        return std::decay_t<R>( std::move( roperand ) );
    }
  };

  using Nop = Join<void>;
  // We actually expect that the type `void` is Nop itself (a.k.a. Join<Join<Join<...>>>),
  // but it's impossible in C++.

  // Make a identity.
  [[nodiscard]] MCO_FORCEINLINE constexpr Nop nop() noexcept
  { return {}; }

  template<typename... Emissions>
  [[nodiscard]] MCO_FORCEINLINE constexpr Join<Nop, Emissions...> concat( Emissions&&... emissions )
  { return { {}, {}, { std::forward<Emissions>( emissions )... } }; }

  //////////////////////////////////////////////////

  template<typename Predicate, typename Positive, typename Negative, typename... Args>
  struct Choice : public Monoid<Choice<Predicate, Positive, Negative, Args...>> {
    static_assert( !( std::is_rvalue_reference_v<Predicate> || std::is_rvalue_reference_v<Positive>
                      || std::is_rvalue_reference_v<Negative>
                      || ( std::is_rvalue_reference_v<Args> || ... ) ) );

    [[no_unique_address]] Predicate predicate;
    [[no_unique_address]] Positive positive;
    [[no_unique_address]] Negative negative;
    [[no_unique_address]] std::tuple<Args...> argument;

    template<typename Self, typename Eff, typename L>
    MCO_FORCEINLINE constexpr decltype( auto ) r_mappend( this Self&& self, Eff&& effect, L&& loperand )
    {
      return std::apply(
        [&]<typename... Params>( Params&&... args ) constexpr
          -> std::common_reference_t<
            std::invoke_result_t<Eff, L, decltype( ( std::forward<Self>( self ).positive ) )>,
            std::invoke_result_t<Eff, L, decltype( ( std::forward<Self>( self ).negative ) )>> {
          if ( std::invoke( std::forward<Self>( self ).predicate, std::forward<Params>( args )... ) )
            return std::invoke( std::forward<Eff>( effect ),
                                std::forward<L>( loperand ),
                                std::forward<Self>( self ).positive );
          else
            return std::invoke( std::forward<Eff>( effect ),
                                std::forward<L>( loperand ),
                                std::forward<Self>( self ).negative );
        },
        std::forward_like<Self>( self.argument ) );
    }
  };

  template<typename Pred>
  struct Currying<Choice, Pred> {
    static_assert( !std::is_rvalue_reference_v<Pred> );

    std::tuple<Pred> capture;

    template<typename Self, typename Positive, typename Negative, typename... Args>
      requires details::traits::TransparentBindableTo<bool, Pred, Args...>
    [[nodiscard]] MCO_FORCEINLINE constexpr Choice<Pred, Positive, Negative, Args...>
      operator()( this Self&& self, Positive&& positive, Negative&& negative, Args&&... args )
    {
      return { {},
               std::get<0>( std::forward<Self>( self ).capture ),
               std::forward<Positive>( positive ),
               std::forward<Negative>( negative ),
               { std::forward<Args>( args )... } };
    }
  };
  template<typename Pred, typename... Args>
  struct Currying<Choice, Pred, void, void, Args...> {
    // void means unspecified
    static_assert( !( std::is_rvalue_reference_v<Pred> || ( std::is_rvalue_reference_v<Args> || ... ) ) );

    std::tuple<Pred, Args...> capture;

    template<typename Self, typename Positive, typename Negative>
    [[nodiscard]] MCO_FORCEINLINE constexpr auto operator()( this Self&& self,
                                                             Positive&& positive,
                                                             Negative&& negative )
    {
      return std::apply(
        [&]<typename P, typename... Params>( P&& pred, Params&&... args ) constexpr {
          return Choice<Pred, Positive, Negative, Args...> { {},
                                                             std::forward<P>( pred ),
                                                             std::forward<Positive>( positive ),
                                                             std::forward<Negative>( negative ),
                                                             { std::forward<Params>( args )... } };
        },
        std::forward_like<Self>( self.capture ) );
    }
  };

  template<typename Predicate>
  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Choice, Predicate> choice( Predicate&& predicate )
  { return { { std::forward<Predicate>( predicate ) } }; }
  template<typename Predicate, typename... Args>
    requires details::traits::TransparentBindableTo<bool, Predicate, Args...>
  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Choice, Predicate, void, void, Args...> choice(
    Predicate&& predicate,
    Args&&... args )
  {
    return {
      { std::forward<Predicate>( predicate ), std::forward<Args>( args )... }
    };
  }
  template<typename Predicate, typename Positive, typename Negative, typename... Args>
    requires details::traits::TransparentBindableTo<bool, Predicate, Args...>
  [[nodiscard]] MCO_FORCEINLINE constexpr Choice<Predicate, Positive, Negative, Args...>
    choice( Predicate&& predicate, Positive&& positive, Negative&& negative, Args&&... args )
  {
    return { {},
             std::forward<Predicate>( predicate ),
             std::forward<Positive>( positive ),
             std::forward<Negative>( negative ),
             { std::forward<Args>( args )... } };
  }

  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Choice, std::identity, void, void, bool> choice(
    bool condition )
  {
    return {
      { {}, condition }
    };
  }
  template<typename Positive, typename Negative>
  [[nodiscard]] MCO_FORCEINLINE constexpr Choice<std::identity, Positive, Negative, bool>
    choice( bool condition, Positive&& positive, Negative&& negative )
  {
    return { {}, {}, std::forward<Positive>( positive ), std::forward<Negative>( negative ), { condition } };
  }

  //////////////////////////////////////////////////

  template<typename Pred, typename Neg>
  struct Currying<Choice, Pred, void, Neg> {
    static_assert( !(std::is_rvalue_reference_v<Pred> || std::is_rvalue_reference_v<Neg>));

    std::tuple<Pred, Neg> capture;

    template<typename Self, typename Positive, typename... Args>
      requires details::traits::TransparentBindableTo<bool, Pred, Args...>
    [[nodiscard]] MCO_FORCEINLINE constexpr Choice<Pred, Positive, Neg, Args...>
      operator()( this Self&& self, Positive&& positive, Args&&... args )
    {
      return { {},
               std::get<0>( std::forward<Self>( self ).capture ),
               std::forward<Positive>( positive ),
               std::get<1>( std::forward<Self>( self ).capture ),
               { std::forward<Args>( args )... } };
    }
  };
  template<typename Pred, typename Neg, typename... Args>
  struct Currying<Choice, Pred, void, Neg, Args...> {
    static_assert( !( std::is_rvalue_reference_v<Pred> || std::is_rvalue_reference_v<Neg>
                      || ( std::is_rvalue_reference_v<Args> || ... ) ) );

    std::tuple<Pred, Neg, Args...> capture;

    template<typename Self, typename Positive>
    [[nodiscard]] MCO_FORCEINLINE constexpr auto operator()( this Self&& self, Positive&& positive )
    {
      return std::apply(
        [&positive]<typename P, typename N, typename... Params>( P&& pred,
                                                                 N&& neg,
                                                                 Params&&... args ) constexpr {
          return Choice<Pred, Positive, Neg, Args...> { {},
                                                        std::forward<P>( pred ),
                                                        std::forward<Positive>( positive ),
                                                        std::forward<N>( neg ),
                                                        { std::forward<Params>( args )... } };
        },
        std::forward_like<Self>( self.capture ) );
    }
  };

  template<typename Predicate>
  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Choice, Predicate, void, Nop> when( Predicate&& predicate )
  {
    return {
      { std::forward<Predicate>( predicate ), {} }
    };
  }
  template<typename Predicate, typename... Args>
    requires details::traits::TransparentBindableTo<bool, Predicate, Args...>
  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Choice, Predicate, void, Nop, Args...> when(
    Predicate&& predicate,
    Args&&... args )
  {
    return {
      { std::forward<Predicate>( predicate ), {}, std::forward<Args>( args )... }
    };
  }
  template<typename Predicate, typename Emission, typename... Args>
    requires details::traits::TransparentBindableTo<bool, Predicate, Args...>
  [[nodiscard]] MCO_FORCEINLINE constexpr Choice<Predicate, Emission, Nop, Args...>
    when( Predicate&& predicate, Emission&& emission, Args&&... args )
  {
    return { {},
             std::forward<Predicate>( predicate ),
             std::forward<Emission>( emission ),
             {},
             { std::forward<Args>( args )... } };
  }

  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Choice, std::identity, void, Nop, bool> when(
    bool condition ) noexcept
  {
    return {
      { {}, {}, condition }
    };
  }
  template<typename Emission>
  [[nodiscard]] MCO_FORCEINLINE constexpr Choice<std::identity, Emission, Nop, bool> when(
    bool condition,
    Emission&& emission )
  { return { {}, {}, std::forward<Emission>( emission ), {}, { condition } }; }

  //////////////////////////////////////////////////

  template<typename Pred, typename Pos>
  struct Currying<Choice, Pred, Pos, void> {
    static_assert( !(std::is_rvalue_reference_v<Pred> || std::is_rvalue_reference_v<Pos>));

    std::tuple<Pred, Pos> capture;

    template<typename Self, typename Negative, typename... Args>
      requires details::traits::TransparentBindableTo<bool, Pred, Args...>
    [[nodiscard]] MCO_FORCEINLINE constexpr auto operator()( this Self&& self,
                                                             Negative&& negative,
                                                             Args&&... args )
    {
      return std::apply(
        [&]<typename P, typename Po>( P&& pred, Po&& pos ) constexpr {
          return Choice<Pred, Pos, Negative, Args...> { {},
                                                        std::forward<P>( pred ),
                                                        std::forward<Po>( pos ),
                                                        std::forward<Negative>( negative ),
                                                        { std::forward<Args>( args )... } };
        },
        std::forward_like<Self>( self.capture ) );
    }
  };
  template<typename Pred, typename Pos, typename... Args>
  struct Currying<Choice, Pred, Pos, void, Args...> {
    static_assert( !( std::is_rvalue_reference_v<Pred> || std::is_rvalue_reference_v<Pos>
                      || ( std::is_rvalue_reference_v<Args> || ... ) ) );

    std::tuple<Pred, Pos, Args...> capture;

    template<typename Self, typename Negative>
    [[nodiscard]] MCO_FORCEINLINE constexpr auto operator()( this Self&& self, Negative&& negative )
    {
      return std::apply(
        [&negative]<typename P, typename Po, typename... Params>( P&& pred,
                                                                  Po&& pos,
                                                                  Params&&... args ) constexpr {
          return Choice<Pred, Pos, Negative, Args...> { {},
                                                        std::forward<P>( pred ),
                                                        std::forward<Po>( pos ),
                                                        std::forward<Negative>( negative ),
                                                        { std::forward<Params>( args )... } };
        },
        std::forward_like<Self>( self.capture ) );
    }
  };

  template<typename Predicate>
  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Choice, Predicate, Nop, void> unless(
    Predicate&& predicate )
  {
    return {
      { std::forward<Predicate>( predicate ), {} }
    };
  }
  template<typename Predicate, typename... Args>
    requires details::traits::TransparentBindableTo<bool, Predicate, Args...>
  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Choice, Predicate, Nop, void, Args...> unless(
    Predicate&& predicate,
    Args&&... args )
  {
    return {
      { std::forward<Predicate>( predicate ), {}, std::forward<Args>( args )... }
    };
  }
  template<typename Predicate, typename Emission, typename... Args>
    requires details::traits::TransparentBindableTo<bool, Predicate, Args...>
  [[nodiscard]] MCO_FORCEINLINE constexpr Choice<Predicate, Nop, Emission, Args...>
    unless( Predicate&& predicate, Emission&& emission, Args&&... args )
  {
    return { {},
             std::forward<Predicate>( predicate ),
             std::forward<Emission>( emission ),
             { std::forward<Args>( args )... } };
  }

  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Choice, std::identity, Nop, void, bool> unless(
    bool condition ) noexcept
  {
    return {
      { {}, {}, condition }
    };
  }
  template<typename Emission>
  [[nodiscard]] MCO_FORCEINLINE constexpr Choice<std::identity, Nop, Emission, bool> unless(
    bool condition,
    Emission&& emission )
  { return { {}, {}, std::forward<Emission>( emission ), {}, { condition } }; }

  //////////////////////////////////////////////////

  template<typename Predicate, typename Emission, typename... Args>
  struct Until : public Monoid<Until<Predicate, Emission, Args...>> {
    static_assert( !( std::is_rvalue_reference_v<Predicate> || std::is_rvalue_reference_v<Emission>
                      || ( std::is_rvalue_reference_v<Args> || ... ) ) );

    [[no_unique_address]] Predicate predicate;
    [[no_unique_address]] Emission emission;
    [[no_unique_address]] std::tuple<Args...> argument;

    template<typename Self, typename Eff, typename L>
    MCO_FORCEINLINE constexpr decltype( auto ) r_mappend( this Self&& self, Eff&& effect, L&& loperand )
    {
      using Result = std::invoke_result_t<Eff, L, decltype( ( self.emission ) )>;
      if constexpr ( std::common_reference_with<L, Result> ) {
        using CommonResult = details::traits::Materialize_t<std::common_reference_t<L, Result>>;
        return std::apply(
          [&]( auto&&... args ) constexpr -> CommonResult {
            // Now the Until is a fold_left/reduce tool, we must return a folded value.
            // And when folding occurs, the loperand is the id element.
            if ( !std::invoke( std::forward<Self>( self ).predicate, args... ) )
              return loperand;

            CommonResult result =
              std::invoke( std::forward<Eff>( effect ), std::forward<L>( loperand ), self.emission );
            while ( std::invoke( std::forward<Self>( self ).predicate, args... ) ) {
              // If result is a loperand ref, then the reference source must come from the input `loperand`.
              if constexpr ( std::is_lvalue_reference_v<CommonResult> )
                std::invoke( std::forward<Eff>( effect ), result, self.emission );
              else
                result = std::invoke( std::forward<Eff>( effect ), std::move( result ), self.emission );
            }
            return result;
          },
          std::forward_like<Self>( self.argument ) );
      } else {
        // apply side effect
        std::apply(
          [&]( auto&&... args ) constexpr {
            while ( std::invoke( std::forward<Self>( self ).predicate, args... ) )
              std::invoke( std::forward<Eff>( effect ), loperand, self.emission );
          },
          std::forward_like<Self>( self.argument ) );
        return loperand;
      }
    }
  };

  template<typename Pred>
  struct Currying<Until, Pred> {
    static_assert( !std::is_rvalue_reference_v<Pred> );

    std::tuple<Pred> capture;

    template<typename Self, typename Emission, typename... Args>
      requires details::traits::BorrowBindableTo<bool, Pred, Args...>
    [[nodiscard]] MCO_FORCEINLINE constexpr Until<Pred, Emission, Args...> operator()( this Self&& self,
                                                                                       Emission&& emission,
                                                                                       Args&&... args )
    {
      return { {},
               std::get<0>( std::forward<Self>( self ).capture ),
               std::forward<Emission>( emission ),
               { std::forward<Args>( args )... } };
    }
  };
  template<typename Pred, typename... Args>
  struct Currying<Until, Pred, Args...> {
    static_assert( !( std::is_rvalue_reference_v<Pred> || ( std::is_rvalue_reference_v<Args> || ... ) ) );

    std::tuple<Pred, Args...> capture;

    template<typename Self, typename Emission>
    [[nodiscard]] MCO_FORCEINLINE constexpr auto operator()( this Self&& self, Emission&& emission )
    {
      return std::apply(
        [&]<typename P, typename... Params>( P&& pred, Params&&... args ) constexpr {
          return Until<Pred, Emission, Args...> { {},
                                                  std::forward<P>( pred ),
                                                  std::forward<Emission>( emission ),
                                                  { std::forward<Params>( args )... } };
        },
        std::forward_like<Self>( self.capture ) );
    }
  };

  template<typename Predicate>
  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Until, Predicate> until( Predicate&& predicate )
  { return { { std::forward<Predicate>( predicate ) } }; }
  template<typename Predicate, typename... Args>
    requires details::traits::BorrowBindableTo<bool, Predicate, Args...>
  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Until, Predicate, Args...> until( Predicate&& predicate,
                                                                                     Args&&... args )
  {
    return {
      { std::forward<Predicate>( predicate ), std::forward<Args>( args )... }
    };
  }
  template<typename Predicate, typename Emission, typename... Args>
    requires details::traits::BorrowBindableTo<bool, Predicate, Args...>
  [[nodiscard]] MCO_FORCEINLINE constexpr Until<Predicate, Emission, Args...> until( Predicate&& predicate,
                                                                                     Emission&& emission,
                                                                                     Args&&... args )
  {
    return { {},
             std::forward<Predicate>( predicate ),
             std::forward<Emission>( emission ),
             { std::forward<Args>( args )... } };
  }

  //////////////////////////////////////////////////

  template<typename Emission>
  struct Until<void, Emission, std::size_t> : public Monoid<Until<void, Emission, std::size_t>> {
    static_assert( !std::is_rvalue_reference_v<Emission> );

    [[no_unique_address]] Emission emission;
    std::tuple<std::size_t> times;

    template<typename Self, typename Eff, typename L>
    MCO_FORCEINLINE constexpr decltype( auto ) r_mappend( this Self&& self, Eff&& effect, L&& loperand )
    {
      using Result = std::invoke_result_t<Eff, L, decltype( self.emission )>;
      if constexpr ( std::common_reference_with<L, Result> ) {
        using CommonResult = details::traits::Materialize_t<std::common_reference_t<L, Result>>;
        return [&] -> CommonResult {
          if ( std::get<0>( self.times ) == 0 )
            return loperand;
          CommonResult result =
            std::invoke( std::forward<Eff>( effect ), std::forward<L>( loperand ), self.emission );
          for ( auto i = 1uz; i < std::get<0>( self.times ); ++i ) {
            if constexpr ( std::is_lvalue_reference_v<CommonResult> )
              std::invoke( std::forward<Eff>( effect ), result, self.emission );
            else
              result = std::invoke( std::forward<Eff>( effect ), std::move( result ), self.emission );
          }
          return result;
        }();
      } else {
        for ( std::size_t i = 0; i < std::get<0>( self.times ); ++i )
          std::invoke( std::forward<Eff>( effect ), loperand, self.emission );
        return loperand;
      }
    }
  };

  template<>
  struct Currying<Until, void, std::size_t> {
    std::tuple<std::size_t> capture;

    template<typename Emission>
    [[nodiscard]] MCO_FORCEINLINE constexpr Until<void, Emission, std::size_t> operator()(
      Emission&& emission ) const
    { return { {}, std::forward<Emission>( emission ), capture }; }
  };

  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Until, void, std::size_t> repeat(
    std::size_t times ) noexcept
  { return { { times } }; }
  template<typename Emission>
  [[nodiscard]] MCO_FORCEINLINE constexpr Until<void, Emission, std::size_t> repeat( std::size_t times,
                                                                                     Emission&& emission )
  { return { {}, std::forward<Emission>( emission ), { times } }; }

  //////////////////////////////////////////////////

  template<typename Prefix, typename Suffix, typename Emission>
  struct Bracket : public Monoid<Bracket<Prefix, Suffix, Emission>> {
    static_assert( !(std::is_rvalue_reference_v<Prefix> || std::is_rvalue_reference_v<Suffix>
                     || std::is_rvalue_reference_v<Emission>));

    [[no_unique_address]] Prefix prefix;
    [[no_unique_address]] Suffix suffix;
    [[no_unique_address]] Emission emission;

    template<typename Self, typename Eff, typename L>
    MCO_FORCEINLINE constexpr decltype( auto ) r_mappend( this Self&& self, Eff&& effect, L&& loperand )
    {
      using Result      = std::invoke_result_t<Eff, L, decltype( ( std::forward<Self>( self ).emission ) )>;
      using FrontResult = std::invoke_result_t<Eff, L, decltype( ( std::forward<Self>( self ).prefix ) )>;
      using BackResult  = std::invoke_result_t<Eff, L, decltype( ( std::forward<Self>( self ).suffix ) )>;
      if constexpr ( requires { typename std::common_reference_t<L, FrontResult, BackResult, Result>; } ) {
        using CommonResult =
          details::traits::Materialize_t<std::common_reference_t<L, FrontResult, BackResult, Result>>;
        CommonResult result = std::invoke( std::forward<Eff>( effect ),
                                           std::forward<L>( loperand ),
                                           std::forward<Self>( self ).prefix );
        if constexpr ( std::is_lvalue_reference_v<CommonResult> ) {
          std::invoke( std::forward<Eff>( effect ), result, std::forward<Self>( self ).emission );
          std::invoke( std::forward<Eff>( effect ), result, std::forward<Self>( self ).suffix );
        } else {
          result = std::invoke( std::forward<Eff>( effect ),
                                std::move( result ),
                                std::forward<Self>( self ).emission );
          std::invoke( std::forward<Eff>( effect ), std::move( result ), std::forward<Self>( self ).suffix );
        }
        return result;
      } else if constexpr ( requires { typename std::common_reference_t<L, FrontResult, Result>; } ) {
        using CommonResult = details::traits::Materialize_t<std::common_reference_t<L, FrontResult, Result>>;
        CommonResult result =
          std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).prefix );
        if constexpr ( std::is_lvalue_reference_v<CommonResult> )
          std::invoke( std::forward<Eff>( effect ), result, std::forward<Self>( self ).emission );
        else
          result = std::invoke( std::forward<Eff>( effect ),
                                std::move( result ),
                                std::forward<Self>( self ).emission );
        std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).suffix );
        return result;
      } else if constexpr ( requires { typename std::common_reference_t<L, Result, BackResult>; } ) {
        using CommonResult = details::traits::Materialize_t<std::common_reference_t<L, Result, BackResult>>;
        std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).prefix );
        CommonResult result = std::invoke( std::forward<Eff>( effect ),
                                           std::forward<L>( loperand ),
                                           std::forward<Self>( self ).emission );
        if constexpr ( std::is_lvalue_reference_v<CommonResult> ) {
          std::invoke( std::forward<Eff>( effect ), result, std::forward<Self>( self ).suffix );
          return result;
        } else
          return std::invoke( std::forward<Eff>( effect ),
                              std::move( result ),
                              std::forward<Self>( self ).emission );
      } else {
        std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).prefix );
        if constexpr ( std::is_void_v<Result> ) {
          std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).emission );
          std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).suffix );
        } else {
          details::traits::Materialize_t<Result> result =
            std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).emission );
          std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).suffix );
          return result;
        }
      }
    }
  };

  template<typename Pre, typename Suf>
  struct Currying<Bracket, Pre, Suf> {
    static_assert( !(std::is_rvalue_reference_v<Pre> || std::is_rvalue_reference_v<Suf>));

    std::tuple<Pre, Suf> capture;

    template<typename Self, typename Emission>
    [[nodiscard]] MCO_FORCEINLINE constexpr Bracket<Pre, Suf, Emission> operator()( this Self&& self,
                                                                                    Emission&& emission )
    {
      return { {},
               std::get<0>( std::forward<Self>( self ).capture ),
               std::get<1>( std::forward<Self>( self ).capture ),
               std::forward<Emission>( emission ) };
    }
  };

  template<typename Prefix, typename Suffix>
  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Bracket, Prefix, Suffix> bracket( Prefix&& prefix,
                                                                                     Suffix&& suffix )
  {
    return {
      { std::forward<Prefix>( prefix ), std::forward<Suffix>( suffix ) }
    };
  }
  template<typename Prefix, typename Suffix, typename Emission>
  [[nodiscard]] MCO_FORCEINLINE constexpr Bracket<Prefix, Suffix, Emission> bracket( Prefix&& prefix,
                                                                                     Suffix&& suffix,
                                                                                     Emission&& emission )
  {
    return { {},
             std::forward<Prefix>( prefix ),
             std::forward<Suffix>( suffix ),
             std::forward<Emission>( emission ) };
  }

  //////////////////////////////////////////////////

  template<typename Quotation, typename Emission>
  struct Bracket<Quotation, void, Emission> : public Monoid<Bracket<Quotation, void, Emission>> {
    static_assert( !(std::is_rvalue_reference_v<Quotation> || std::is_rvalue_reference_v<Emission>));

    [[no_unique_address]] Quotation quotation;
    [[no_unique_address]] Emission emission;

    template<typename Self, typename Eff, typename L>
    MCO_FORCEINLINE constexpr decltype( auto ) r_mappend( this Self&& self, Eff&& effect, L&& loperand )
    {
      using SideResult = std::invoke_result_t<Eff, L, decltype( ( self.quotation ) )>;
      using Result     = std::invoke_result_t<Eff, L, decltype( ( std::forward<Self>( self ).emission ) )>;
      if constexpr ( requires { typename std::common_reference_t<L, SideResult, Result>; } ) {
        using CommonResult = details::traits::Materialize_t<std::common_reference_t<L, SideResult, Result>>;
        CommonResult result =
          std::invoke( std::forward<Eff>( effect ), std::forward<L>( loperand ), self.quotation );
        if constexpr ( std::is_lvalue_reference_v<CommonResult> ) {
          std::invoke( std::forward<Eff>( effect ), result, std::forward<Self>( self ).emission );
          std::invoke( std::forward<Eff>( effect ), result, self.quotation );
        } else {
          result = std::invoke( std::forward<Eff>( effect ),
                                std::move( result ),
                                std::forward<Self>( self ).emission );
          result = std::invoke( std::forward<Eff>( effect ), std::move( result ), self.quotation );
        }
        return result;
      } else if constexpr ( std::common_reference_with<L, Result> ) {
        using CommonResult = details::traits::Materialize_t<Result>;
        std::invoke( std::forward<Eff>( effect ), loperand, self.quotation );
        CommonResult result =
          std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).emission );
        std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).quotation );
        return result;
      } else {
        std::invoke( std::forward<Eff>( effect ), loperand, self.quotation );
        if constexpr ( std::is_void_v<Result> ) {
          std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).emission );
          std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).quotation );
        } else {
          details::traits::Materialize_t<Result> result =
            std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).emission );
          std::invoke( std::forward<Eff>( effect ), loperand, std::forward<Self>( self ).quotation );
          return result;
        }
      }
    }
  };

  template<typename Quo>
  struct Currying<Bracket, Quo, void> {
    static_assert( !std::is_rvalue_reference_v<Quo> );

    std::tuple<Quo> capture;

    template<typename Self, typename Emission>
    [[nodiscard]] MCO_FORCEINLINE constexpr Bracket<Quo, void, Emission> operator()( this Self&& self,
                                                                                     Emission&& emission )
    { return { {}, std::get<0>( std::forward<Self>( self ).capture ), std::forward<Emission>( emission ) }; }
  };

  template<typename Quotation>
  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Bracket, Quotation, void> quote( Quotation&& quotation )
  { return { { std::forward<Quotation>( quotation ) } }; }
  template<typename Quotation, typename Emission>
  [[nodiscard]] MCO_FORCEINLINE constexpr Bracket<Quotation, void, Emission> quote( Quotation&& quotation,
                                                                                    Emission&& emission )
  { return { {}, std::forward<Quotation>( quotation ), std::forward<Emission>( emission ) }; }

  //////////////////////////////////////////////////

  template<typename Separator, typename Projection, typename Range>
  struct Intercalate : public Monoid<Intercalate<Separator, Projection, Range>> {
    static_assert( !(std::is_rvalue_reference_v<Separator> || std::is_rvalue_reference_v<Projection>
                     || std::is_rvalue_reference_v<Range>));
    static_assert( !(std::ranges::view<std::remove_reference_t<Range>> && std::is_lvalue_reference_v<Range>));

    [[no_unique_address]] Separator separator;
    [[no_unique_address]] Projection projection;
    [[no_unique_address]] Range range;

    template<typename Self, typename Eff, typename L>
    MCO_FORCEINLINE constexpr decltype( auto ) r_mappend( this Self&& self, Eff&& effect, L&& loperand )
    {
      using Result =
        std::invoke_result_t<Eff,
                             L,
                             std::invoke_result_t<decltype( ( std::forward<Self>( self ).projection ) ),
                                                  std::ranges::range_reference_t<decltype( (
                                                    std::forward<Self>( self ).range ) )>>>;
      using SideResult = std::invoke_result_t<Eff, L, decltype( ( self.separator ) )>;
      auto first       = std::ranges::begin( std::forward<Self>( self ).range );
      auto last        = std::ranges::end( std::forward<Self>( self ).range );
      if constexpr ( requires { typename std::common_reference_t<L, SideResult, Result>; } ) {
        using CommonResult = details::traits::Materialize_t<std::common_reference_t<L, SideResult, Result>>;
        return [&] -> CommonResult {
          if ( first == last )
            return loperand;
          CommonResult result = std::invoke( std::forward<Eff>( effect ),
                                             std::forward<L>( loperand ),
                                             std::invoke( std::forward<Self>( self ).projection, *first ) );
          for ( first = std::ranges::next( first ); first != last; first = std::ranges::next( first ) ) {
            if constexpr ( std::is_lvalue_reference_v<CommonResult> ) {
              std::invoke( std::forward<Eff>( effect ), result, self.separator );
              std::invoke( std::forward<Eff>( effect ),
                           result,
                           std::invoke( std::forward<Self>( self ).projection, *first ) );
            } else {
              result = std::invoke( std::forward<Eff>( effect ), std::move( result ), self.separator );
              result = std::invoke( std::forward<Eff>( effect ),
                                    std::move( result ),
                                    std::invoke( std::forward<Self>( self ).projection, *first ) );
            }
          }
          return result;
        }();
      } else if constexpr ( std::common_reference_with<L, Result> ) {
        using CommonResult = details::traits::Materialize_t<std::common_reference_t<L, Result>>;
        return [&] -> CommonResult {
          if ( first == last )
            return loperand;
          CommonResult result = std::invoke( std::forward<Eff>( effect ),
                                             loperand,
                                             std::invoke( std::forward<Self>( self ).projection, *first ) );
          for ( first = std::ranges::next( first ); first != last; first = std::ranges::next( first ) ) {
            std::invoke( std::forward<Eff>( effect ), result, self.separator );
            if constexpr ( std::is_lvalue_reference_v<CommonResult> )
              std::invoke( std::forward<Eff>( effect ),
                           result,
                           std::invoke( std::forward<Self>( self ).projection, *first ) );
            else
              result = std::invoke( std::forward<Eff>( effect ),
                                    std::move( result ),
                                    std::invoke( std::forward<Self>( self ).projection, *first ) );
          }
          return result;
        }();
      } else {
        if ( first == last )
          return loperand;
        std::invoke( std::forward<Eff>( effect ),
                     loperand,
                     std::invoke( std::forward<Self>( self ).projection, *first ) );
        for ( first = std::ranges::next( first ); first != last; first = std::ranges::next( first ) ) {
          std::invoke( std::forward<Eff>( effect ), loperand, self.separator );
          std::invoke( std::forward<Eff>( effect ),
                       loperand,
                       std::invoke( std::forward<Self>( self ).projection, *first ) );
        }
        return loperand;
      }
    }
  };

  template<typename Sep, typename Proj>
  struct Currying<Intercalate, Sep, Proj> {
    static_assert( !(std::is_rvalue_reference_v<Sep> || std::is_rvalue_reference_v<Proj>));

    std::tuple<Sep, Proj> capture;

    template<typename Self, typename Range>
      requires( std::ranges::range<std::remove_reference_t<Range>>
                && !std::ranges::view<std::remove_reference_t<Range>>
                && details::traits::Projectionable<Proj, Range> )
    [[nodiscard]] MCO_FORCEINLINE constexpr Intercalate<Sep, Proj, Range> operator()( this Self&& self,
                                                                                      Range&& range )
    {
      return { {},
               std::get<0>( std::forward<Self>( self ).capture ),
               std::get<1>( std::forward<Self>( self ).capture ),
               std::forward<Range>( range ) };
    }
    template<typename Self, typename View>
      requires( std::ranges::view<std::remove_reference_t<View>>
                && details::traits::Projectionable<Proj, View> )
    [[nodiscard]] MCO_FORCEINLINE constexpr Intercalate<Sep, Proj, std::remove_reference_t<View>> operator()(
      this Self&& self,
      View&& view )
    {
      return { {},
               std::get<0>( std::forward<Self>( self ).capture ),
               std::get<1>( std::forward<Self>( self ).capture ),
               std::forward<View>( view ) };
    }
  };
  template<typename Sep>
  struct Currying<Intercalate, Sep, void> {
    static_assert( !std::is_rvalue_reference_v<Sep> );

    std::tuple<Sep> capture;

    template<typename Self, typename Projection, typename Range>
      requires( std::ranges::range<std::remove_reference_t<Range>>
                && !std::ranges::view<std::remove_reference_t<Range>>
                && details::traits::Projectionable<Projection, Range> )
    [[nodiscard]] MCO_FORCEINLINE constexpr Intercalate<Sep, Projection, Range>
      operator()( this Self&& self, Projection&& projection, Range&& range )
    {
      return { {},
               std::get<0>( std::forward<Self>( self ).capture ),
               std::forward<Projection>( projection ),
               std::forward<Range>( range ) };
    }
    template<typename Self, typename Projection, typename View>
      requires( std::ranges::view<std::remove_reference_t<View>>
                && details::traits::Projectionable<Projection, View> )
    [[nodiscard]] MCO_FORCEINLINE constexpr Intercalate<Sep, Projection, std::remove_reference_t<View>>
      operator()( this Self&& self, Projection&& projection, View&& view )
    {
      return { {},
               std::get<0>( std::forward<Self>( self ).capture ),
               std::forward<Projection>( projection ),
               std::forward<View>( view ) };
    }
  };

  template<typename Separator>
  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Intercalate, Separator, void> intercalate(
    Separator&& separator )
  { return { { std::forward<Separator>( separator ) } }; }
  template<typename Separator, typename Projection>
  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Intercalate, Separator, Projection> intercalate(
    Separator&& separator,
    Projection&& projection )
  {
    return {
      { std::forward<Separator>( separator ), std::forward<Projection>( projection ) }
    };
  }

  template<typename Separator, typename Range>
    requires( std::ranges::range<std::remove_reference_t<Range>>
              && !std::ranges::view<std::remove_reference_t<Range>> )
  [[nodiscard]] MCO_FORCEINLINE constexpr Intercalate<Separator, std::identity, Range> intercalate(
    Separator&& separator,
    Range&& range )
  { return { {}, std::forward<Separator>( separator ), {}, std::forward<Range>( range ) }; }
  template<typename Separator, typename Projection, typename Range>
    requires( details::traits::Projectionable<Projection, Range>
              && std::ranges::range<std::remove_reference_t<Range>>
              && !std::ranges::view<std::remove_reference_t<Range>> )
  [[nodiscard]] MCO_FORCEINLINE constexpr Intercalate<Separator, Projection, Range>
    intercalate( Separator&& separator, Projection&& projection, Range&& range )
  {
    return { {},
             std::forward<Separator>( separator ),
             std::forward<Projection>( projection ),
             std::forward<Range>( range ) };
  }

  template<typename Separator, typename View>
    requires std::ranges::view<std::remove_reference_t<View>>
  [[nodiscard]] MCO_FORCEINLINE constexpr Intercalate<Separator, std::identity, std::remove_reference_t<View>>
    intercalate( Separator&& separator, View&& view )
  { return { {}, std::forward<Separator>( separator ), {}, std::forward<View>( view ) }; }
  template<typename Separator, typename Projection, typename View>
    requires( details::traits::Projectionable<Projection, View>
              && std::ranges::view<std::remove_reference_t<View>> )
  [[nodiscard]] MCO_FORCEINLINE constexpr Intercalate<Separator, Projection, std::remove_reference_t<View>>
    intercalate( Separator&& separator, Projection&& projection, View&& view )
  {
    return { {},
             std::forward<Separator>( separator ),
             std::forward<Projection>( projection ),
             std::forward<View>( view ) };
  }

  //////////////////////////////////////////////////

  template<typename Projection>
  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Intercalate, Nop, Projection> through(
    Projection&& projection )
  {
    return {
      { {}, std::forward<Projection>( projection ) }
    };
  }
  template<typename Projection, typename Range>
    requires( details::traits::Projectionable<Projection, Range>
              && std::ranges::range<std::remove_reference_t<Range>>
              && !std::ranges::view<std::remove_reference_t<Range>>
              && details::traits::Projectionable<Projection, Range> )
  [[nodiscard]] MCO_FORCEINLINE constexpr Intercalate<Nop, Projection, Range> through(
    Projection&& projection,
    Range&& range )
  { return { {}, {}, std::forward<Projection>( projection ), std::forward<Range>( range ) }; }
  template<typename Projection, typename View>
    requires( details::traits::Projectionable<Projection, View>
              && std::ranges::view<std::remove_reference_t<View>>
              && details::traits::Projectionable<Projection, View> )
  [[nodiscard]] MCO_FORCEINLINE constexpr Intercalate<Nop, Projection, std::remove_reference_t<View>> through(
    Projection&& projection,
    View&& view )
  { return { {}, {}, std::forward<Projection>( projection ), std::forward<View>( view ) }; }

  template<typename Range>
    requires( std::ranges::range<std::remove_reference_t<Range>>
              && !std::ranges::view<std::remove_reference_t<Range>> )
  [[nodiscard]] MCO_FORCEINLINE constexpr Intercalate<Nop, std::identity, Range> through( Range&& range )
  { return { {}, {}, {}, std::forward<Range>( range ) }; }
  template<typename View>
    requires std::ranges::view<std::remove_reference_t<View>>
  [[nodiscard]] MCO_FORCEINLINE constexpr Intercalate<Nop, std::identity, std::remove_reference_t<View>>
    through( View&& view )
  { return { {}, {}, {}, std::forward<View>( view ) }; }

  //////////////////////////////////////////////////

#ifdef __cpp_exceptions
  template<typename Trap, typename Emission>
  struct Attempt : public Monoid<Attempt<Trap, Emission>> {
    static_assert( !(std::is_rvalue_reference_v<Trap> || std::is_rvalue_reference_v<Emission>));

    [[no_unique_address]] Trap trap;
    [[no_unique_address]] Emission emission;

    template<typename Self, typename Eff, typename L>
    MCO_FORCEINLINE constexpr auto r_mappend( this Self&& self, Eff&& effect, L&& loperand )
      -> std::common_reference_t<
        std::invoke_result_t<Eff, L, decltype( ( std::forward<Self>( self ).emission ) )>,
        std::invoke_result_t<
          Eff,
          L,
          std::invoke_result_t<decltype( ( std::forward<Self>( self ).trap ) ), std::exception_ptr>>>
    try {
      return std::invoke( std::forward<Eff>( effect ),
                          std::forward<L>( loperand ),
                          std::forward<Self>( self ).emission );
    } catch ( ... ) {
      return std::invoke( std::forward<Eff>( effect ),
                          std::forward<L>( loperand ),
                          std::invoke( std::forward<Self>( self ).trap, std::current_exception() ) );
    }
  };

  template<typename Trap>
  struct Currying<Attempt, Trap> {
    static_assert( !std::is_rvalue_reference_v<Trap> );

    std::tuple<Trap> capture;

    template<typename Self, typename Emission>
    [[nodiscard]] MCO_FORCEINLINE constexpr Attempt<Trap, Emission> operator()( this Self&& self,
                                                                                Emission&& emission )
    { return { {}, std::get<0>( std::forward<Self>( self ).capture ), std::forward<Emission>( emission ) }; }
  };

  inline constexpr auto ignore = +[]( const std::exception_ptr& ) constexpr noexcept { return nop(); };

  /// @param trap The exception handling callback.
  template<details::traits::Bindable<std::exception_ptr> Trap>
  [[nodiscard]] MCO_FORCEINLINE constexpr Currying<Attempt, Trap> attempt( Trap&& trap )
  { return { std::forward<Trap>( trap ) }; }
  /// @param trap The exception handling callback must accept a std::exception_ptr object and return a type
  ///             that can be combined with the current left operand; you can simply return `Nop`.
  template<details::traits::Bindable<std::exception_ptr> Trap, typename Emission>
  [[nodiscard]] MCO_FORCEINLINE constexpr Attempt<Trap, Emission> attempt( Trap&& trap, Emission&& emission )
  { return { {}, std::forward<Trap>( trap ), std::forward<Emission>( emission ) }; }
#endif
} // namespace mco

#undef MCO_FORCEINLINE

#endif
