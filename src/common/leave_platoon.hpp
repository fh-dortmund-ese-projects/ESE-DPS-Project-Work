
#ifndef LEAVE_PLATOON_HPP
#define LEAVE_PLATOON_HPP

#include "platoon_manager.hpp"
#include "leadership_handover.hpp"
#include "gap_controller.hpp"

#include <vector>

namespace platoon {

class LeavePlatoon {

private:
    PlatoonManager& manager;
    LeadershipHandover& handover;
    GapController& gap_controller;

public:

    LeavePlatoon(
        PlatoonManager& platoon_manager,
        LeadershipHandover& leadership_handover,
        GapController& gap)
        : manager(platoon_manager),
          handover(leadership_handover),
          gap_controller(gap) {}

    bool leave(
        int truck_id,
        const std::vector<int>& accepting_candidates) {

        Truck* truck = manager.getTruck(truck_id);

        // Validate the request.
        if (truck == nullptr ||
            truck->status != TruckStatus::IN_PLATOON) {
            return false;
        }

        bool was_leader = (truck->role == TruckRole::LEADER);

        // A leader must transfer leadership first.
        if (was_leader) {

            if (!handover.handoverPlanned(
                    truck_id, accepting_candidates)) {
                return false;
            }
        }

        // Check whether the remaining platoon has safe gaps.
        const auto& trucks = manager.getAllTrucks();

        std::vector<Truck> remaining_trucks;

        for (const auto& member : trucks) {
            if (member.id != truck_id) {
                remaining_trucks.push_back(member);
            }
        }

        if (!gap_controller.areAllGapsSafe(remaining_trucks)) {
            return false;
        }

        // Mark departure and remove the truck.
        truck = manager.getTruck(truck_id);

        if (truck == nullptr) {
            return false;
        }

        truck->status = TruckStatus::LEAVING;

        return manager.removeTruck(truck_id);
    }
};

} // namespace platoon

#endif
