
#ifndef PLATOON_MANAGER_HPP
#define PLATOON_MANAGER_HPP

#include "truck.hpp"

#include <vector>
#include <algorithm>

namespace platoon {

class PlatoonManager {

private:
    std::vector<Truck> trucks;

public:

    // Add a new truck to the platoon.
    bool addTruck(const Truck& new_truck) {

        // Prevent duplicate truck IDs.
        if (getTruck(new_truck.id) != nullptr) {
            return false;
        }

        Truck truck = new_truck;

        // The first truck automatically becomes the leader.
        if (trucks.empty()) {
            truck.role = TruckRole::LEADER;
        } else {
            truck.role = TruckRole::FOLLOWER;
        }

        truck.status = TruckStatus::IN_PLATOON;

        trucks.push_back(truck);

        return true;
    }

    // Find a truck using its ID.
    Truck* getTruck(int truck_id) {

        for (auto& truck : trucks) {
            if (truck.id == truck_id) {
                return &truck;
            }
        }

        return nullptr;
    }

    // Get the current leader.
    Truck* getLeader() {

        for (auto& truck : trucks) {
            if (truck.role == TruckRole::LEADER &&
                truck.status == TruckStatus::IN_PLATOON) {
                return &truck;
            }
        }

        return nullptr;
    }

    // Change the current leader.
    bool setLeader(int new_leader_id) {

        Truck* new_leader = getTruck(new_leader_id);

        // The new leader must be an available platoon member.
        if (new_leader == nullptr ||
            new_leader->status != TruckStatus::IN_PLATOON) {
            return false;
        }

        // Update the roles of all trucks.
        for (auto& truck : trucks) {
            truck.role = TruckRole::FOLLOWER;
        }

        new_leader->role = TruckRole::LEADER;

        return true;
    }

    // Remove a truck after its departure is confirmed.
    bool removeTruck(int truck_id) {

        Truck* truck = getTruck(truck_id);

        if (truck == nullptr) {
            return false;
        }

        // A leader must hand over leadership before removal.
        if (truck->role == TruckRole::LEADER) {
            return false;
        }

        auto it = std::find_if(
            trucks.begin(),
            trucks.end(),
            [truck_id](const Truck& t) {
                return t.id == truck_id;
            }
        );

        if (it != trucks.end()) {
            trucks.erase(it);
            return true;
        }

        return false;
    }

    // Get the number of trucks currently in the platoon.
    std::size_t getTruckCount() const {
        return trucks.size();
    }

    // Check whether a truck belongs to the platoon.
    bool containsTruck(int truck_id) const {

        for (const auto& truck : trucks) {
            if (truck.id == truck_id) {
                return true;
            }
        }

        return false;
    }

    // Access all platoon members.
    const std::vector<Truck>& getAllTrucks() const {
        return trucks;
    }
};

} // namespace platoon

#endif
