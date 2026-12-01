
#include <iostream>
#include <vector>
#include <string>

struct Truck {
    int id;
    std::string role;
    double position;  // meters
    double speed;     // m/s
};

// Calculate distance between consecutive trucks
double calculateDistance(
    const Truck& leader,
    const Truck& follower
) {
    return leader.position - follower.position;
}

// Update vehicle position
void updatePosition(Truck& truck, double dt) {
    truck.position += truck.speed * dt;
}

int main() {
    std::vector<Truck> trucks = {
        {0, "Leader",     100.0, 20.0},
        {1, "Follower 1",  65.0, 20.0},
        {2, "Follower 2",  30.0, 20.0}
    };

    double dt = 1.0; // Simulation step: 1 second

    for (int step = 0; step < 5; ++step) {
        std::cout << "\nTime: " << step << " s\n";

        for (size_t i = 0; i < trucks.size(); ++i) {
            std::cout << trucks[i].role
                      << " | Speed: " << trucks[i].speed
                      << " m/s";

            if (i > 0) {
                std::cout << " | Gap: "
                          << calculateDistance(
                                 trucks[i - 1], trucks[i])
                          << " m";
            }

            std::cout << '\n';
        }

        for (auto& truck : trucks) {
            updatePosition(truck, dt);
        }
    }

    return 0;
}
