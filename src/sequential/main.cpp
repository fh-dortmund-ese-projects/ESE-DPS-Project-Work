
// #include <iostream>
// #include <vector>
// #include <string>

// struct Truck {
//     int id;
//     std::string role;
//     double position;  // meters
//     double speed;     // m/s
// };

// // Calculate distance between consecutive trucks
// double calculateDistance(
//     const Truck& leader,
//     const Truck& follower
// ) {
//     return leader.position - follower.position;
// }

// // Update vehicle position
// void updatePosition(Truck& truck, double dt) {
//     truck.position += truck.speed * dt;
// }

// int main() {
//     std::vector<Truck> trucks = {
//         {0, "Leader",     100.0, 20.0},
//         {1, "Follower 1",  65.0, 20.0},
//         {2, "Follower 2",  30.0, 20.0}
//     };

//     double dt = 1.0; // Simulation step: 1 second

//     for (int step = 0; step < 5; ++step) {
//         std::cout << "\nTime: " << step << " s\n";

//         for (size_t i = 0; i < trucks.size(); ++i) {
//             std::cout << trucks[i].role
//                       << " | Speed: " << trucks[i].speed
//                       << " m/s";

//             if (i > 0) {
//                 std::cout << " | Gap: "
//                           << calculateDistance(
//                                  trucks[i - 1], trucks[i])
//                           << " m";
//             }

//             std::cout << '\n';
//         }

//         for (auto& truck : trucks) {
//             updatePosition(truck, dt);
//         }
//     }

//     return 0;
// }


// #include <iostream>

// #include "common/truck.hpp"
// #include "common/platoon_manager.hpp"

// int main() {

//     platoon::PlatoonManager manager;

//     manager.addTruck(platoon::Truck(1, platoon::TruckRole::LEADER, 80.0));
//     manager.addTruck(platoon::Truck(2, platoon::TruckRole::FOLLOWER, 80.0));
//     manager.addTruck(platoon::Truck(3, platoon::TruckRole::FOLLOWER, 80.0));

//     std::cout << "Number of trucks: "
//               << manager.getTruckCount() << std::endl;

//     platoon::Truck* leader = manager.getLeader();

//     if (leader != nullptr) {
//         std::cout << "Current leader: Truck "
//                   << leader->id << std::endl;
//     }

//     manager.setLeader(2);

//     leader = manager.getLeader();

//     if (leader != nullptr) {
//         std::cout << "New leader: Truck "
//                   << leader->id << std::endl;
//     }

//     manager.removeTruck(3);

//     std::cout << "Trucks after removal: "
//               << manager.getTruckCount() << std::endl;

//     return 0;
// }


// #include <iostream>

// #include "common/truck.hpp"
// #include "common/platoon_manager.hpp"
// #include "common/gap_controller.hpp"

// int main() {

//     platoon::PlatoonManager manager;

//     manager.addTruck(platoon::Truck(1, platoon::TruckRole::LEADER, 80.0));
//     manager.addTruck(platoon::Truck(2, platoon::TruckRole::FOLLOWER, 80.0));
//     manager.addTruck(platoon::Truck(3, platoon::TruckRole::FOLLOWER, 80.0));

//     platoon::GapController gap_controller(5.0, 10.0);

//     // Set initial gaps.
//     platoon::Truck* truck2 = manager.getTruck(2);
//     platoon::Truck* truck3 = manager.getTruck(3);

//     truck2->distance_to_front = 10.0;
//     truck3->distance_to_front = 8.0;

//     std::cout << "Are all gaps safe? "
//               << (gap_controller.areAllGapsSafe(manager.getAllTrucks())
//                       ? "Yes" : "No")
//               << std::endl;

//     // Attempt an unsafe gap adjustment.
//     bool result = gap_controller.adjustGap(*truck2, 3.0);

//     std::cout << "Unsafe adjustment accepted? "
//               << (result ? "Yes" : "No")
//               << std::endl;

//     // Apply a safe gap adjustment.
//     result = gap_controller.adjustGap(*truck2, 12.0);

//     std::cout << "Safe adjustment accepted? "
//               << (result ? "Yes" : "No")
//               << std::endl;

//     return 0;
// }


// #include <iostream>

// #include "common/truck.hpp"
// #include "common/platoon_manager.hpp"
// #include "common/gap_controller.hpp"
// #include "common/leadership_handover.hpp"
// #include "common/leave_platoon.hpp"

// int main() {

//     platoon::PlatoonManager manager;

//     manager.addTruck(platoon::Truck(1, platoon::TruckRole::LEADER));
//     manager.addTruck(platoon::Truck(2, platoon::TruckRole::FOLLOWER));
//     manager.addTruck(platoon::Truck(3, platoon::TruckRole::FOLLOWER));

//     // Set safe gaps.
//     manager.getTruck(2)->distance_to_front = 10.0;
//     manager.getTruck(3)->distance_to_front = 10.0;

//     platoon::GapController gap_controller(5.0, 10.0);

//     platoon::LeadershipHandover handover(manager);

//     platoon::LeavePlatoon leave_service(
//         manager,
//         handover,
//         gap_controller
//     );

//     std::cout << "--- UC-02: Leave Platoon ---" << std::endl;

//     // Truck 1 is the leader. Truck 2 accepts leadership.
//     bool result = leave_service.leave(1, {2});

//     std::cout << "Departure successful: "
//               << (result ? "Yes" : "No") << std::endl;

//     std::cout << "Remaining trucks: "
//               << manager.getTruckCount() << std::endl;

//     platoon::Truck* leader = manager.getLeader();

//     if (leader != nullptr) {
//         std::cout << "Current leader: Truck "
//                   << leader->id << std::endl;
//     }

//     std::cout << "Truck 1 still in platoon: "
//               << (manager.containsTruck(1) ? "Yes" : "No")
//               << std::endl;

//     return 0;
// }


#include <iostream>

#include "common/truck.hpp"
#include "common/platoon_manager.hpp"
#include "common/gap_controller.hpp"
#include "common/leadership_handover.hpp"
#include "common/breakdown_handler.hpp"

int main() {

    platoon::PlatoonManager manager;

    manager.addTruck(platoon::Truck(1, platoon::TruckRole::LEADER));
    manager.addTruck(platoon::Truck(2, platoon::TruckRole::FOLLOWER));
    manager.addTruck(platoon::Truck(3, platoon::TruckRole::FOLLOWER));

    // Set safe gaps.
    manager.getTruck(2)->distance_to_front = 10.0;
    manager.getTruck(3)->distance_to_front = 10.0;

    platoon::GapController gap_controller(5.0, 10.0);

    platoon::LeadershipHandover handover(manager);

    platoon::BreakdownHandler breakdown_handler(
        manager,
        handover,
        gap_controller
    );

    std::cout << "--- UC-05: Member Breakdown ---" << std::endl;

    // Truck 1 is the leader and has broken down.
    bool result = breakdown_handler.handleBreakdown(1, {2, 3});

    std::cout << "Breakdown handled: "
              << (result ? "Yes" : "No") << std::endl;

    std::cout << "Remaining trucks: "
              << manager.getTruckCount() << std::endl;

    platoon::Truck* leader = manager.getLeader();

    if (leader != nullptr) {
        std::cout << "Current leader: Truck "
                  << leader->id << std::endl;
    }

    std::cout << "Truck 1 still in platoon: "
              << (manager.containsTruck(1) ? "Yes" : "No")
              << std::endl;

    return 0;
}
