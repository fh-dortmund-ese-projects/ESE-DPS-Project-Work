# Communication Protocol — Initial Specification

## Objective and scope

The Truck Platooning Protocol (TPP) coordinates leader and follower trucks for
joining, leaving, status exchange, and fault handling. This first implementation
covers only a simulated join over UDP on the local loopback interface
(`127.0.0.1`). It does not connect to real vehicles or control physical trucks.

## Communication approach

- Vehicle-to-Vehicle (V2V) communication.
- Leader-follower coordination with predecessor-follower status exchange.
- Periodic status messages and event-driven coordination messages.
- Each truck owns its state; other trucks use validated received messages.
- Configuration is read-only while a scenario is running.

## Data classification and ownership

| Category | Examples |
|---|---|
| Physical | Position, speed, acceleration, braking state |
| Communication | Sender/receiver IDs, message type, timestamp, sequence |
| Control | Target distance, desired acceleration, braking intent |
| Coordination | Truck ID, membership, predecessor ID, join/leave status |
| Configuration | Update interval, timeout, acceleration limits, simulation step |

Each truck maintains its own local state. Remote state is obtained from validated
messages and kept in a local communication buffer. Direct access to another
truck's internal control state is avoided; concurrent shared data must be
synchronized.

## Selected protocol stack

| Layer | Selection |
|---|---|
| Application | Custom Truck Platooning Protocol (TPP) |
| Serialization | JSON |
| Transport | UDP datagrams |
| Network | IPv4 |
| C++ interface | POSIX sockets |

The current simulator uses UDP sockets bound only to `127.0.0.1`. UDP loss
recovery, acknowledgements/retries, heartbeats, and communication timeout
handling remain open implementation work. The demo must not be connected to a
real V2V network, radio, or vehicle controller.

## Communication topology

| Information | Sender | Receiver |
|---|---|---|
| Vehicle status and control intent | Preceding truck | Immediate follower |
| Join/leave request | Requesting truck | Leader |
| Join/leave response | Leader | Requesting truck |
| Membership update | Leader | Candidate and affected trucks |
| Emergency notification | Leader | Active followers |
| Emergency notification | Follower | Immediate successor |

## Common message envelope

| Field | Type | Meaning |
|---|---|---|
| `protocolVersion` | integer | Protocol version; currently `1` |
| `messageType` | string | TPP message name |
| `senderId` | string | Originating truck ID |
| `receiverId` | string | Intended truck ID |
| `sequenceNumber` | unsigned integer | Per-sender/receiver ordering |
| `timestampMs` | integer | Message creation time in Unix milliseconds |
| `payload` | object | Data specific to the message type |

Sequence numbers increase separately for each sender/receiver pair. Receivers
reject unknown protocol versions, malformed headers, unexpected senders,
duplicate/out-of-order messages, and messages older than the configured
freshness limit.

Example `JOIN_REQUEST`:

```json
{
  "protocolVersion": 1,
  "messageType": "JOIN_REQUEST",
  "senderId": "T1",
  "receiverId": "T0",
  "sequenceNumber": 1,
  "timestampMs": 1797885000000,
  "payload": {
    "requestId": "join-T1-1",
    "platoonId": "P1",
    "truckId": "T1",
    "desiredPosition": "TAIL",
    "currentStatus": {
      "positionM": 100.0,
      "lengthM": 18.0,
      "speedMps": 20.0,
      "accelerationMps2": 0.0,
      "braking": false
    }
  }
}
```

Positions are longitudinal front-bumper coordinates in metres, increasing in
the direction of travel. The bumper gap from a predecessor to its follower is:

```text
gapM = predecessor.positionM - predecessor.lengthM - follower.positionM
```

The initial join policy uses
`requiredGapM = max(minimumGapM, candidate.speedMps * timeHeadwaySeconds)`.
These values are scenario configuration for demonstration only, not
real-vehicle safety thresholds.

## Join message flow (UC-01)

1. The candidate enters `Joining` and sends `JOIN_REQUEST` to the leader.
2. The leader validates the request, candidate ID, platoon capacity, and tail
   gap. It sends `JOIN_RESPONSE` with status `ACCEPTED`, or status `REJECTED`
   and a reason such as `UNSAFE_GAP`, `DUPLICATE_TRUCK_ID`, or `PLATOON_FULL`.
3. The candidate independently checks the assigned predecessor and required
   gap. If the check succeeds, the leader sends `JOIN_PENDING` to current
   followers so they know which truck is preparing to join.
4. The candidate sends `JOIN_COMPLETED` to the leader after the safe-gap check.
5. The leader commits the membership change and broadcasts
   `MEMBERSHIP_UPDATE` with a new version and ordered truck/predecessor list.
   The candidate enters `Following`; existing followers update their membership
   view.

The simulator seeds status values for each truck. Periodic
`STATUS_UPDATE`/heartbeat, retransmission, and communication-failure behavior
are follow-up work; they are not yet part of the join executable.

## Message types

| Message | Sender → receiver | Payload |
|---|---|---|
| `JOIN_REQUEST` | Candidate → leader | Request/platoon/truck IDs, desired position, current status |
| `JOIN_RESPONSE` | Leader → candidate | Decision, reason, predecessor status, measured and required gap |
| `JOIN_PENDING` | Leader → current followers | Request ID, candidate ID, assigned predecessor, target position |
| `JOIN_COMPLETED` | Candidate → leader | Request ID, platoon ID, safe-gap confirmation, measured gap |
| `MEMBERSHIP_UPDATE` | Leader → candidate and current followers | Membership version, ordered members and predecessor IDs |
| `STATUS_UPDATE` | Predecessor → immediate follower | Position, speed, acceleration, braking status (planned) |
| `CONTROL_INTENT` | Predecessor/leader → follower | Desired acceleration or braking intention (planned) |
| `EVENT_NOTIFICATION` | Leader/follower → followers/successor | Emergency or fault event and status (planned) |
| `LEAVE_REQUEST` / `LEAVE_RESPONSE` | Member ↔ leader | Leave request and approval (planned) |

## Communication rules and parameters

- Coordination messages are checked for version, sender, receiver, sequence,
  freshness, and required payload fields.
- Emergency events should not wait for the next periodic status update.
- Missing valid status updates should trigger communication-failure handling
  once the timeout behavior is implemented.
- Membership changes are serialized by the leader. Parallel truck calculations
  must use an immutable membership snapshot.
- Emergency handling takes priority over normal cooperative driving.

Initial design targets (not implemented or safety-validated):

| Parameter | Proposed value |
|---|---|
| Status update interval | 100 ms |
| Communication timeout | 300 ms |
| Maximum status age | 300 ms |
| Simulation time step | 100 ms |

## Development status

Implemented: sequential localhost UDP/JSON join exchange and safe-gap,
duplicate-ID, and capacity checks. Pthreads, OpenMP, leave handling, periodic
status exchange, timeout recovery, and FreeRTOS are not yet implemented.
