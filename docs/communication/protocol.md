
# Communication Protocol — Initial Specification

## Objective

Define the communication approach between the leader truck and follower trucks to support platoon coordination, safe following, and fault handling.

## Communication Approach

- Vehicle-to-Vehicle (V2V) communication.
- Hybrid leader-follower and predecessor-follower architecture.
- Continuous exchange of vehicle status information.
- Event driven communication for joining, leaving, and emergencies.
- Independent local control and communication-failure handling.

## Data Classification

| Data Category | Description | Examples |
|---|---|---|
| Physical Data | Current physical state of the truck | Position, speed, acceleration |
| Communication Data | Information used for message exchange and validation | Sender ID, receiver ID, message type, timestamp, sequence number |
| Control Data | Information used for vehicle control | Target distance, desired acceleration, braking command |
| Coordination Data | Information required for platoon management | Truck ID, platoon membership, predecessor ID, join/leave status |
| Configuration Data | System and simulation parameters | Update interval, communication timeout, acceleration limits, simulation time step |

## Data Ownership and Access

- Each truck maintains and updates its own local state.
- Remote vehicle information is accessed through received communication messages.
- Received data is stored in a local communication buffer.
- Configuration data is shared as read-only information.
- Direct access to another truck's internal control state is avoided.
- Concurrent access to shared resources is synchronized where necessary.

## Protocol Selection

The system proposes a custom application-specific Truck Platooning Protocol (TPP) over UDP.

| Layer | Selected Technology |
|---|---|
| Application Protocol | Custom TPP |
| Data Serialization | JSON |
| Transport Protocol | UDP |
| Network Protocol | IPv4 |
| Communication Interface | POSIX Sockets |

UDP is selected because vehicle status information is time sensitive and frequently updated. It allows newer messages to arrive independently without waiting for retransmission of previous data.

Message validation, acknowledgments where necessary, sequence numbers and timeout handling are managed at the application level.

## Communication Topology

| Information | Sender | Receiver |
|---|---|---|
| Vehicle Status | Preceding Truck | Immediate Follower |
| Control Intent | Preceding Truck | Immediate Follower |
| Join/Leave Request | Requesting Truck | Leader |
| Join/Leave Response | Leader | Requesting Truck |
| Membership Update | Leader | Affected Trucks |
| Emergency Notification | Leader | All Active Followers |
| Emergency Notification | Follower | Immediate Successor |

## Message Types

### UC-01 — Truck Joining and Leaving

- JOIN_REQUEST
- JOIN_RESPONSE
- LEAVE_REQUEST
- LEAVE_RESPONSE
- MEMBERSHIP_UPDATE
- STATUS_UPDATE

### UC-02 — Maintaining Safe Following Distance

- STATUS_UPDATE
- CONTROL_INTENT
- EVENT_NOTIFICATION

### UC-03 — Emergency and Communication Failure Handling

- EVENT_NOTIFICATION
- CONTROL_INTENT
- STATUS_UPDATE

## Message Structure

Each message consists of a common header and a message-specific payload.

| Header Field | Description |
|---|---|
| Protocol Version | Current protocol version |
| Message Type | Identifies the purpose of the message |
| Sender ID | Originating truck |
| Receiver ID | Destination truck |
| Sequence Number | Message ordering and duplicate detection |
| Timestamp | Message generation time |

The payload contains relevant physical, control or coordination data depending on the message type.

| Message Type | Payload Information |
|---|---|
| STATUS_UPDATE | Position, speed, acceleration, braking status |
| CONTROL_INTENT | Desired acceleration or braking intention |
| JOIN_REQUEST | Truck ID, current vehicle status |
| JOIN_RESPONSE | Request ID, acceptance status, assigned predecessor |
| LEAVE_REQUEST | Truck ID, request ID |
| LEAVE_RESPONSE | Request ID, departure approval |
| MEMBERSHIP_UPDATE | Platoon members, predecessor assignments, configuration version |
| EVENT_NOTIFICATION | Event type, event status |

## Communication Rules

1. Trucks periodically exchange relevant vehicle status, even when vehicle values remain unchanged.
2. Receivers validate message sender, sequence number and freshness.
3. Emergency events are transmitted without waiting for the next periodic status update.
4. Communication availability is monitored through periodic status messages.
5. Missing valid status updates within the configured timeout trigger communication-failure handling.
6. Outdated or duplicate status messages are discarded.
7. Coordination messages use acknowledgments and bounded retries where necessary.
8. Followers switch to local fallback control when communication becomes unavailable and valid local information remains available.
9. Emergency handling takes priority over normal cooperative driving.

## Communication Parameters

| Parameter | Proposed Value |
|---|---|
| Status Update Interval | 100 ms |
| Communication Timeout | 300 ms |
| Maximum Status Age | 300 ms |
| Simulation Time Step | 100 ms |

## System Integration

The communication module exchanges information between individual trucks and provides validated remote vehicle data to the local controller.

| Component | Responsibility |
|---|---|
| Data Management | Maintain local vehicle and received communication data |
| Protocol Module | Message generation, encoding, decoding and validation |
| Communication Module | Message transmission and reception through UDP sockets |
| Control Module | Process available information and calculate vehicle control commands |
| Sequential C++ | Initial functional and communication validation |
| Pthreads | Concurrent communication and truck execution |
| OpenMP | Parallel vehicle-state and control calculations |

All implementations use common data structures, message definitions and control logic.

## Use Case Mapping

- UC-01: Join/leave requests, responses and membership management.
- UC-02: Periodic vehicle status exchange and distance control.
- UC-03: Emergency notifications and communication failure detection through status update timeouts.

## Open Engineering Decisions

- Detailed message payload definitions and C++ data structures.
- Socket and communication buffer implementation.
- Thread synchronization and shared-memory access.
- Message acknowledgment and recovery procedures.
- Clock synchronization and timestamp validation.
- Communication latency, packet loss and performance evaluation.

## Development Status

The communication architecture and protocol represent an initial specification. Implementation, integration, performance evaluation and safety validation are pending.

