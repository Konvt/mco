#include "mco/mco.hpp"
#include <algorithm>
#include <iostream>
#include <random>
#include <sstream>
#include <vector>

int main()
{
  std::mt19937_64 rd { std::random_device {}() };
  {
    std::stringstream ss;

    ss << mco::lift( []( int a, int b ) { return a + b; } )( 10, 20 ) << " | ";

    ss << mco::join( "-" )( "A", "B", "C" ) << " | ";

    ss << mco::bracket( '<', '>' )( "Inner" ) << " ";
    ss << mco::quote( '"' )( "String" ) << " | ";

    ss << mco::repeat( 3 )( '!' ) << " | ";

    ss << mco::choice( std::identity {} )( "true", "false", std::bernoulli_distribution {}( rd ) );

    std::cout << ss.str() << std::endl;
  }
  std::cout << mco::repeat( 10, '=' ) << std::endl;
  {
    std::stringstream ss;

    ss << mco::bracket( '[', ']', "LOG" ) << ' ' << mco::when( true )( "Condition passed." ) << ' '
       << mco::repeat( 2, mco::quote( '*', "star" ) ) << ' ' << mco::unless( false )( "No errors found." );

    std::cout << ss.str() << std::endl;
  }
  std::cout << mco::repeat( 10, '=' ) << std::endl;
  {
    std::stringstream ss;
    std::vector<int> numbers;
    std::ranges::sample( std::views::iota( -10, 10 ), std::back_inserter( numbers ), 10, rd );

    auto trap_handler = []( const std::exception_ptr& ) {
      return mco::quote( mco::repeat( 3, '!' ), " EXCEPTION CAUGHT " );
    };

    auto projection = []( int x ) {
      // pass rvalue ref to store the value itself
      return mco::choice(
        x % 2 != 0,
        mco::lift( []( int n ) { return std::format( "({}: odd)", n ); }, std::move( x ) ),    // NOLINT
        mco::lift( []( int n ) { return std::format( "({}: even)", n ); }, std::move( x ) ) ); // NOLINT
    };

    ss << mco::attempt( trap_handler )(
      mco::bracket( "Result List: { ", " }", mco::intercalate( ", ", projection )( numbers ) ) )
       << '\n';

    ss << mco::attempt( trap_handler,
                        mco::pure( [] -> mco::Nop { throw std::runtime_error( "THROW AN EXCEPTION" ); } ) )
       << '\n';
    ss << mco::attempt( mco::ignore,
                        mco::pure( [] -> mco::Nop { throw std::runtime_error( "THROW AN EXCEPTION" ); } ) )
       << "Nothing happened";

    std::cout << ss.str() << std::endl;
  }
}
