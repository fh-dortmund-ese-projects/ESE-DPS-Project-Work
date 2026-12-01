# Communication Protocol — Initial Specification


## Objective

Define the communication approach between the leader truck and follower trucks to support platoon coordination, safe following, and fault handling.

## Communication Approach

- Vehicle-to-Vehicle (V2V) communication
- Leader follower architecture
- Periodic status and heartbeat messages
- Event driven communication for joining, leaving, and emergencies
- Local sensor-based fallback during communication failures

## Message Types

Use Case: UC-01 — Truck Joining and Leaving
Message Types: JOIN_REQUEST, JOIN_RESPONSE, LEAVE_REQUEST, STATUS_UPDATE, HEARTBEAT

Use Case: UC-02 — Maintaining Safe Following Distance
Message Types: STATUS_UPDATE, CONTROL_INTENT, HEARTBEAT, EVENT_NOTIFICATION

Use Case: UC-03 — Emergency and Communication Failure Handling
Message Types: EVENT_NOTIFICATION, CONTROL_INTENT, HEARTBEAT, STATUS_UPDATE

## Communication Rules

1. Trucks periodically exchange relevant vehicle status.
2. Receivers validate message sender, sequence number and freshness.
3. Emergency events are transmitted without waiting for the next periodic status update.
4. Missing or outdated messages trigger communication-failure handling.
5. Followers rely on local sensing and fallback control when communication becomes unavailable.

## Use Case Mapping

- UC-01: Join/leave requests and responses.
- UC-02: Periodic vehicle status exchange and distance control.
- UC-03: Emergency notifications and communication failure detection.

## Open Engineering Decisions

- Underlying network technology and transport
- Exact message format and required fields
- Communication frequency and timeout thresholds
- Leader-to-all versus predecessor-to-follower routing
- Message reliability and recovery procedures



