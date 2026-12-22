#ifndef EVENTS_HPP
#define EVENTS_HPP

#include<bits/stdc++.h>
#include <string>

namespace platoon {

// Types of events supported by the simulation.
enum class EventType {

    // UC-02: Leave Platoon
    LEAVE_REQUEST,
    LEAVE_APPROVED,
    LEAVE_REJECTED,
    DEPARTURE_COMPLETED,

    // UC-04: Leadership Handover
    HANDOVER_REQUEST,
    HANDOVER_ACCEPTED,
    HANDOVER_REJECTED,
    LEADER_UNAVAILABLE,
    SUCCESSOR_CLAIM,
    LEADER_ANNOUNCEMENT,
    HANDOVER_COMPLETED,
    HANDOVER_FAILED,

    // UC-05: Member Breakdown
    BREAKDOWN_DETECTED,
    MEMBER_FAILURE,
    SAFE_SEPARATION_REQUEST,
    SAFE_SEPARATION_APPROVED,
    SAFE_SEPARATION_REJECTED,

    // Shared events
    GAP_ADJUSTMENT,
    SAFE_STOP
};

// Represents an event generated during the simulation.
struct Event {

    EventType type;

    int truck_id;
    int target_truck_id;

    string details;

    Event(EventType event_type,
          int source_id,
          int target_id = -1,
          const std::string& description = "")
        : type(event_type),
          truck_id(source_id),
          target_truck_id(target_id),
          details(description) {}
};

} // namespace platoon

#endif
