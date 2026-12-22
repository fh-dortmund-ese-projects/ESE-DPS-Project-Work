#pragma once

#include <string>

namespace platoon {

enum class TruckRole { Leader, Follower };

struct VehicleStatus {
  double positionM{0.0};
  double lengthM{0.0};
  double speedMps{0.0};
  double accelerationMps2{0.0};
  bool braking{false};
};

struct Truck {
  std::string id;
  TruckRole role{TruckRole::Follower};
  VehicleStatus status;
};

}  // namespace platoon
