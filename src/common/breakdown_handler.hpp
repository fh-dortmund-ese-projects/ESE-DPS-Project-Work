
#ifndef BREAKDOWN_HANDLER_HPP
#define BREAKDOWN_HANDLER_HPP

#include "platoon_manager.hpp"
#include "leadership_handover.hpp"
#include "gap_controller.hpp"

#include <vector>

namespace platoon {

class BreakdownHandler {

private:
    PlatoonManager& manager;
    LeadershipHandover& handover;
    GapController& gap_controller;

public:

    BreakdownHandler(
        PlatoonManager& platoon_manager,
        LeadershipHandover& leadership_handover,
        GapController& gap)
        : manager(platoon_manager),
          handover(leadership_handover),
          gap_controller(gap) {}

    bool handleBreakdown(
        int truck_id,
        const std::vector<int>& succession_order) {

        Truck* affected_truck = manager.getTruck(truck_id);

        // Validate the affected truck.
        if (affected_truck == nullptr ||
            affected_truck->status != TruckStatus::IN_PLATOON) {
            return false;
        }

        bool was_leader =
            (affected_truck->role == TruckRole::LEADER);

        // Mark the truck as having a breakdown.
        affected_truck->status = TruckStatus::BREAKDOWN_DETECTED;

        // If the affected truck is the leader, perform handover.
        if (was_leader) {

            // handoverUnexpected expects the current leader.
            affected_truck->status = TruckStatus::IN_PLATOON;

            if (!handover.handoverUnexpected(
                    truck_id, succession_order)) {
                affected_truck->status = TruckStatus::UNAVAILABLE;
                return false;
            }
        }

        // Check the remaining platoon members' gaps.
        std::vector<Truck> remaining_trucks;

        for (const auto& member : manager.getAllTrucks()) {
            if (member.id != truck_id) {
                remaining_trucks.push_back(member);
            }
        }

        if (!gap_controller.areAllGapsSafe(remaining_trucks)) {
            affected_truck = manager.getTruck(truck_id);

            if (affected_truck != nullptr) {
                affected_truck->status = TruckStatus::UNAVAILABLE;
            }

            return false;
        }

        // Confirm safe removal.
        affected_truck = manager.getTruck(truck_id);

        if (affected_truck == nullptr) {
            return false;
        }

        affected_truck->status = TruckStatus::LEAVING;

        return manager.removeTruck(truck_id);
    }
};

} // namespace platoon

#endif
