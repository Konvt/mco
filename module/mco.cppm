module;

#include "mco/mco.hpp"

export module mco;

export namespace mco {
  using mco::Currying;
  using mco::Monoid;

  using mco::Lift;
  using mco::lift;

  using mco::Join;
  using mco::join;

  using mco::concat;
  using mco::Nop;
  using mco::nop;

  using mco::Choice;
  using mco::choice;
  using mco::unless;
  using mco::when;

  using mco::repeat;
  using mco::Until;
  using mco::until;

  using mco::Bracket;
  using mco::bracket;
  using mco::quote;

  using mco::Intercalate;
  using mco::intercalate;
  using mco::through;

  using mco::Attempt;
  using mco::attempt;
  using mco::ignore;
} // namespace mco
