#include "dobot_quad/client/led.h"

#include <algorithm>
#include <map>
#include <stdexcept>
#include <tuple>

#include "transport.h"

namespace dobot_quad::client {
namespace {

grpc_comm::LegName to_proto(Leg leg) {
  switch (leg) {
    case Leg::kFl: return grpc_comm::LEG_FL;
    case Leg::kFr: return grpc_comm::LEG_FR;
    case Leg::kRl: return grpc_comm::LEG_RL;
    case Leg::kRr: return grpc_comm::LEG_RR;
    case Leg::kFillFront: return grpc_comm::LEG_FILL_FRONT;
    case Leg::kFillBack: return grpc_comm::LEG_FILL_BACK;
  }
  throw std::invalid_argument("unknown leg");
}

std::tuple<uint8_t, uint8_t, uint8_t> rgb(Color color) {
  switch (color) {
    case Color::kOff: return {0, 0, 0};
    case Color::kRed: return {255, 0, 0};
    case Color::kOrange: return {255, 128, 0};
    case Color::kYellow: return {255, 255, 0};
    case Color::kGreen: return {0, 255, 0};
    case Color::kCyan: return {0, 255, 255};
    case Color::kBlue: return {0, 0, 255};
    case Color::kPurple: return {128, 0, 255};
    case Color::kWhite: return {255, 255, 255};
  }
  return {0, 0, 0};
}

uint8_t scale(uint8_t channel, uint8_t brightness) {
  return static_cast<uint8_t>((static_cast<unsigned>(channel) * brightness + 127u) / 255u);
}

bool is_main(Leg leg) {
  return leg == Leg::kFl || leg == Leg::kFr || leg == Leg::kRl || leg == Leg::kRr;
}

}  // namespace

bool Led::set_legs(const std::vector<LegColor>& colors) {
  static const Leg kMain[] = {Leg::kFl, Leg::kFr, Leg::kRl, Leg::kRr};
  std::map<Leg, LegColor> explicit_colors;
  for (const auto& color : colors) {
    if (!is_main(color.leg)) {
      throw std::invalid_argument("LED fill lights are not supported");
    }
    explicit_colors[color.leg] = color;
  }

  grpc_comm::SetLedsRequest request;
  for (const auto leg : kMain) {
    LegColor value;
    const auto explicit_it = explicit_colors.find(leg);
    if (explicit_it != explicit_colors.end()) {
      value = explicit_it->second;
    } else {
      const auto cache_it = cache_.find(leg);
      value = cache_it != cache_.end() ? cache_it->second : LegColor{leg, 0, 0, 0, 255};
    }
    cache_[leg] = value;

    auto* command = request.add_commands();
    command->set_leg(to_proto(leg));
    command->set_r(scale(value.r, value.brightness));
    command->set_g(scale(value.g, value.brightness));
    command->set_b(scale(value.b, value.brightness));
    command->set_brightness(255);
  }
  return transport_.set_leds(request);
}

bool Led::set_leg(Leg leg, uint8_t r, uint8_t g, uint8_t b, uint8_t brightness) {
  return set_legs({LegColor{leg, r, g, b, brightness}});
}

bool Led::set_leg(Leg leg, Color color, uint8_t brightness) {
  const auto value = rgb(color);
  return set_leg(leg, std::get<0>(value), std::get<1>(value), std::get<2>(value), brightness);
}

bool Led::set_all(Color color, uint8_t brightness) {
  const auto value = rgb(color);
  return set_legs({{Leg::kFl, std::get<0>(value), std::get<1>(value), std::get<2>(value), brightness},
                   {Leg::kFr, std::get<0>(value), std::get<1>(value), std::get<2>(value), brightness},
                   {Leg::kRl, std::get<0>(value), std::get<1>(value), std::get<2>(value), brightness},
                   {Leg::kRr, std::get<0>(value), std::get<1>(value), std::get<2>(value), brightness}});
}

bool Led::set_brightness(Leg leg, uint8_t brightness) {
  const auto it = cache_.find(leg);
  const LegColor current = it != cache_.end() ? it->second : LegColor{leg, 255, 255, 255, 255};
  return set_leg(leg, current.r, current.g, current.b, brightness);
}

bool Led::turn_off(Leg leg) {
  const auto it = cache_.find(leg);
  const uint8_t brightness = it != cache_.end() ? it->second.brightness : 255;
  return set_leg(leg, 0, 0, 0, brightness);
}

bool Led::reset(const std::vector<Leg>& legs) {
  grpc_comm::ResetLedsRequest request;
  for (const auto leg : legs) {
    request.add_legs(to_proto(leg));
  }
  const bool ok = transport_.reset_leds(request);
  if (ok) {
    if (legs.empty()) {
      cache_.clear();
    } else {
      for (const auto leg : legs) {
        cache_.erase(leg);
      }
    }
  }
  return ok;
}

}  // namespace dobot_quad::client
