
#ifndef GAP_CONTROLLER_HPP
#define GAP_CONTROLLER_HPP

#include "truck.hpp"

#include <vector>
#include <cstddef>

namespace platoon {

class GapController {

private:
    double minimum_gap;
    double desired_gap;

public:

    explicit GapController(double min_gap = 5.0,
                           double target_gap = 10.0)
        : minimum_gap(min_gap),
          desired_gap(target_gap) {}

    // Check whether the distance between two trucks is safe.
    bool isGapSafe(double distance) const {
        return distance >= minimum_gap;
    }

    // Check whether a truck has reached the desired gap.
    bool isDesiredGapReached(double distance) const {
        return distance >= desired_gap;
    }

    // Request a gap adjustment for a truck.
    bool adjustGap(Truck& truck, double new_distance) {

        if (new_distance < minimum_gap) {
            return false;
        }

        truck.distance_to_front = new_distance;

        return true;
    }

    // Check whether all gaps in the platoon are safe.
    bool areAllGapsSafe(const std::vector<Truck>& trucks) const {

        if (trucks.size() <= 1) {
            return true;
        }

        // The first truck is the leader.
        for (std::size_t i = 1; i < trucks.size(); ++i) {

            if (!isGapSafe(trucks[i].distance_to_front)) {
                return false;
            }
        }

        return true;
    }

    double getMinimumGap() const {
        return minimum_gap;
    }

    double getDesiredGap() const {
        return desired_gap;
    }
};

} // namespace platoon

#endif
