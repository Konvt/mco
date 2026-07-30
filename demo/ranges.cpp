#include "mco/mco.hpp"
#include <algorithm>
#include <format>
#include <iostream>
#include <random>
#include <vector>
using namespace std::string_literals;

int main()
{
  std::mt19937_64 rd { std::random_device {}() };
  {
    std::vector<std::string> weekdays { "Monday", "Tuesday",  "Wednesday", "Thursday",
                                        "Friday", "Saturday", "Sunday" };

    auto result = "Left folding:\t"s;
    result += mco::intercalate( ", ", weekdays );
    std::cout << result << std::endl;
    std::cout << "Right folding:\t"s + mco::intercalate( ", ", weekdays | std::views::reverse ) << std::endl;
  }
  std::cout << mco::repeat( 10, '=' ) << std::endl;
  {
    std::vector<int> numbers;
    std::ranges::sample( std::views::iota( -10, 10 ), std::back_inserter( numbers ), 10, rd );
    std::ranges::shuffle( numbers, rd );

    std::cout << "Sum:\t\t" << 0 + mco::through( numbers ) << std::endl;

    std::cout << "Squares:\t"s
                   + mco::intercalate(
                     " | ",
                     []( int x ) { return std::format( "[{}]^2={}", x, x * x ); },
                     numbers )
              << std::endl;

    std::cout << "Sum of squares:\t" << 0 + mco::through( []( int x ) { return x * x; }, numbers )
              << std::endl;

    std::cout << "Filtered:\t"s
                   + mco::intercalate(
                     ", ",
                     []( int x ) {
                       return mco::choice( [x] { return x % 2 == 0; },
                                           mco::pure( [x] { return std::format( "<EVEN:{}>", x ); } ),
                                           mco::pure( [x] { return std::to_string( x ); } ) );
                     },
                     numbers )
              << std::endl;

    std::cout << "Sum of evens:\t" << 0 + mco::through( []( int x ) { return x % 2 == 0 ? x : 0; }, numbers )
              << std::endl;

    std::cout << "Quoted:\t\t"s
                   + mco::intercalate(
                     "; ",
                     []( int x ) {
                       return mco::quote( '"',
                                          mco::lift( []( int n ) { return std::to_string( n ); }, x * 10 ) );
                     },
                     numbers )
              << std::endl;
  }
}
