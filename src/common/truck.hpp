#ifndef TRUCK_HPP
#define TRUCK_HPP

namespace platoon {

// Identifies the role of a truck in the platoon.
enum class TruckRole {
    LEADER,
    FOLLOWER
};

// Describes the current state of a truck.
enum class TruckStatus {
    IN_PLATOON,
    LEAVE_REQUESTED,
    BREAKDOWN_DETECTED,
    UNAVAILABLE,
    LEAVING,
    OUTSIDE_PLATOON
};

// Basic information about each truck.
struct Truck {
    int id;
    TruckRole role;
    TruckStatus status;

    double speed;
    double distance_to_front;

    // Constructor
    Truck(int truck_id,
          TruckRole truck_role,
          double truck_speed = 0.0,
          double distance = 0.0)
        : id(truck_id),
          role(truck_role),
          status(TruckStatus::IN_PLATOON),
          speed(truck_speed),
          distance_to_front(distance) {}
};

} // namespace platoon

#endif
