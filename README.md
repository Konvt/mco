# Monoidal Combinator Operations
A C++23 header-only expression combinator library built around Monoid algebraic structures. `mco` allows lazy composition of stream output, string formatting, conditional logic, loops, and custom operations using any binary operators (`+`, `<<`, `/`, `->*`, etc.).

## Features
- **Monoid Abstraction:** Wraps evaluation in lazily composed structures evaluated via binary operators.
- **Modern C++23:** Built with concepts, deduce this (explicit object parameters), and fold expressions.
- **Zero Overhead:** Fully inlined templates designed to compile down to direct, imperative operations.
- **Header-only:** Single file header `#include <mco/mco.hpp>`.

## Quick Examples
### 1.Formatting & Composition
Combine formatting combinators directly with any stream object.

```cpp
int main()
{
  std::stringstream ss;

  ss << mco::lift( []( int a, int b ) { return a + b; }, 10, 20 ) << " | "
     << mco::join( '-', 'A', 'B', 'C' ) << " | "
     << mco::bracket( '<', '>', "Inner" ) << ' ' << mco::quote( '"', "String" ) << " | "
     << mco::repeat( 3, '!' ) << " | "
     << mco::choice( std::identity {}, "true", "false", true );

  std::cout << ss.str() << '\n';
  // Output: 30 | A-B-C | <Inner> "String" | !!! | true
}
```
### 2.Ranges & Iteration
Iterate and join views or containers dynamically.

```cpp
int main()
{
  using namespace std::string_literals;
  std::vector<std::string> days { "Mon", "Tue", "Wed" };

  // Intercalate (Join elements of a range with a separator)
  std::cout << ( "Days: "s += mco::intercalate( ", ", days ) ) << '\n';
  // Output: Days: Mon, Tue, Wed

  // Process elements via projection
  std::vector<int> nums { 1, 2, 3 };
  std::cout << "Squares: "s
                 + mco::intercalate(
                   " | ",
                   []( int x ) { return std::format( "[{}]^2={}", x, x * x ); },
                   nums )
            << '\n';
  // Output: Squares: [1]^2=1 | [2]^2=4 | [3]^2=9

  // Sum reduction via operator+
  std::cout << "Sum: " << ( 0 + mco::through( nums ) ) << '\n';
  // Output: Sum: 6
}
```
### 3.Custom Operator Dispatching
Chain side-effects over containers using arbitrary operators (e.g., ->*).

```cpp
struct Listener {
  std::string name;
  void handle( const std::string& event ) const
  { std::cout << "[" << name << "] received: " << event << '\n'; }
};

struct EventBus {
  std::string event;
  void operator->*( const Listener& l ) const { l.handle( event ); }
};

int main()
{
  std::vector<Listener> listeners { { "Audio" }, { "UI" } };
  EventBus bus { "PLAYER_JOINED" };

  // Dispatch event to all listeners using operator->*
  bus->*mco::through( listeners );
}
```
### 4.Exception Trapping (`mco::attempt`)
Safely handle exceptions during combinator evaluation.

```cpp
auto handler = []( const std::exception_ptr& ) { return " EXCEPTION CAUGHT "; };

std::cerr << mco::attempt( handler, mco::pure( [] -> mco::Nop { throw std::runtime_error( "Error" ); } ) );
// Stream output: " EXCEPTION CAUGHT "
```

## Core API Reference
| Combinator                             | Description                                                                   |
| -------------------------------------- | ----------------------------------------------------------------------------- |
| `mco::lift(fn, args...)`               | Packs a callable and arguments into a monoid action.                          |
| `mco::pure(fn)`                        | Lifts a nullary callable object into a monoid action.                         |
| `mco::join(sep, items...)`             | Joins items using `sep` as a separator.                                       |
| `mco::intercalate(sep, [proj], range)` | Folds or iterates over a range separated by `sep` (with optional projection). |
| `mco::through([proj], range)`          | Folds or iterates over a range without a separator.                           |
| `mco::choice(pred, pos, neg)`          | Evaluates `pos` or `neg` based on the predicate condition.                    |
| `mco::when(cond, emission)`            | Emits `emission` only if `cond` is `true`.                                    |
| `mco::unless(cond, emission)`          | Emits `emission` only if `cond` is `false`.                                   |
| `mco::bracket(pre, suf, elem)`         | Encloses `elem` with `pre` and `suf`.                                         |
| `mco::quote(quo, elem)`                | Encloses `elem` with symmetrical `quo` delimiters.                            |
| `mco::repeat(n, elem)`                 | Repeats `elem` for `n` iterations.                                            |
| `mco::until(pred, elem)`               | Repeats `elem` while `pred` returns `true`.                                   |
| `mco::attempt(handler, action)`        | Traps exceptions during combinator evaluation.                                |
| `mco::nop()`                           | Identity monoid element (no-operation).                                       |

## Integration
### FetchContent
Add the following lines to your `CMakeLists.txt`:

```cmake
include(FetchContent)
FetchContent_Declare(
  mco
  GIT_REPOSITORY https://github.com/Konvt/mco.git
  GIT_TAG        main
)
FetchContent_MakeAvailable(mco)
# ...
target_link_libraries(YourProject PRIVATE mco::mco)
```
### Git submodule
Use `git` to introduce `mco` as a sub-module into your project directory:

```bash
git submodule add https://github.com/Konvt/mco path/to/mco
git submodule update --init --recursive
```

Then, add the following lines to your `CMakeLists.txt`:

```cmake
add_subdirectory(path/to/mco)
# ...
add_executable(YourProject ${SOURCES})
target_link_libraries(YourProject PRIVATE mco)
```
### C++20 Module
If you are using a compiler that already supports the `module` feature, you can use the `mco.cppm` file in the `module/` and import it within your project.
### Header-only
You can copy `include/mco` to the inclusion path of the project, and then directly include the corresponding header file within the source file.

## License
This project is licensed under the MIT License.
