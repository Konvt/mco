#include "mco/mco.hpp"
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
namespace fs = std::filesystem;

struct RouteSegment {
  std::string name;
  bool enabled;
};

struct GameEvent {
  std::string type;
  int payload_id;
};
struct IEventListener {
  std::string name;

  void handle( const GameEvent& e ) const
  { std::cout << std::format( "  -> [{}] processed event: {} (ID: {})\n", name, e.type, e.payload_id ); }
};
struct EventBus {
  GameEvent event;

  void operator->*( const IEventListener& listener ) const { listener.handle( event ); }
};

int main()
{
  {
    std::vector<RouteSegment> segments = {
      { "users",                true  },
      { "internal_debug_token", false },
      { "profile",              true  },
      { "avatar.png",           true  }
    };

    fs::path full_route =
      fs::path( "api" ) / "v2"
      / mco::through(
        []( const RouteSegment& seg ) { return mco::when( seg.enabled, fs::path( seg.name ) ); },
        segments );

    std::cout << std::format( "Generated Cross-Platform Route: {}", full_route.generic_string() )
              << std::endl;
  }
  std::cout << mco::repeat( 10, '=' );
  {
    std::vector<IEventListener> listeners = { { "AudioEngine" }, { "AchievementSystem" }, { "UIRenderer" } };

    GameEvent kill_event { .type = "ENEMY_KILLED", .payload_id = 114514 };
    EventBus bus { kill_event };

    std::cout << "Broadcasting Game Event:\n";

    bus->*mco::through( listeners );
  }
}
