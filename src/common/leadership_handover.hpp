
#ifndef LEADERSHIP_HANDOVER_HPP
#define LEADERSHIP_HANDOVER_HPP

#include "platoon_manager.hpp"

#include <vector>
#include <algorithm>

namespace platoon {

class LeadershipHandover {

private:
    PlatoonManager& manager;
    unsigned int leadership_term;

public:

    explicit LeadershipHandover(PlatoonManager& platoon_manager)
        : manager(platoon_manager),
          leadership_term(0) {}

    bool handoverPlanned(
        int current_leader_id,
        const std::vector<int>& accepting_candidates) {

        Truck* current_leader = manager.getLeader();

        if (current_leader == nullptr ||
            current_leader->id != current_leader_id) {
            return false;
        }

        for (const auto& truck : manager.getAllTrucks()) {

            if (truck.role != TruckRole::FOLLOWER ||
                truck.status != TruckStatus::IN_PLATOON) {
                continue;
            }

            bool accepted = std::find(
                accepting_candidates.begin(),
                accepting_candidates.end(),
                truck.id
            ) != accepting_candidates.end();

            if (accepted) {
                if (manager.setLeader(truck.id)) {
                    leadership_term++;
                    return true;
                }
            }
        }

        return false;
    }

    bool handoverUnexpected(
        int failed_leader_id,
        const std::vector<int>& succession_order) {

        Truck* failed_leader = manager.getLeader();

        if (failed_leader == nullptr ||
            failed_leader->id != failed_leader_id) {
            return false;
        }

        failed_leader->status = TruckStatus::UNAVAILABLE;

        for (int candidate_id : succession_order) {

            Truck* candidate = manager.getTruck(candidate_id);

            if (candidate == nullptr ||
                candidate->status != TruckStatus::IN_PLATOON ||
                candidate->role != TruckRole::FOLLOWER) {
                continue;
            }

            if (manager.setLeader(candidate_id)) {
                leadership_term++;
                return true;
            }
        }

        return false;
    }

    unsigned int getLeadershipTerm() const {
        return leadership_term;
    }
};

} // namespace platoon

#endif
