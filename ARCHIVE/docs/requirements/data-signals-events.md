# Data, Signals, and Events

## Use-case overview

| Use case | Objective | Data/signals/events |
|---|---|---|
| UC-01: Join/leave platoon | Coordinate safe entry into or exit from the platoon | Truck ID, speed, position, distance; acceleration, braking, heartbeat; join, leave, communication failure |
| UC-02: Maintaining following distance | Adjust follower speed and braking to maintain the required gap | Speed, distance, position, truck ID; acceleration, braking, heartbeat; emergency braking, communication failure |
| UC-03: Emergency/failure handling | Respond to sudden braking or communication loss | Truck ID, speed, distance, optional position; braking, heartbeat, acceleration; emergency braking, communication failure |

## UC-01 join data

This specification defines the data needed by the first join simulation.
Distances use metres, speed uses metres per second, acceleration uses metres
per second squared, and timestamps use Unix epoch milliseconds.

### Shared vehicle status

| Field | Type | Owner | Meaning |
|---|---|---|---|
| `truckId` | string | Each truck | Stable truck identifier |
| `positionM` | number | Each truck | Longitudinal front-bumper coordinate; increases in direction of travel |
| `lengthM` | number | Each truck | Vehicle length, used to calculate bumper-to-bumper gap |
| `speedMps` | number | Each truck | Current speed |
| `accelerationMps2` | number | Each truck | Current acceleration |
| `braking` | boolean | Each truck | Whether braking is active |
| `platoonId` | string | Leader | Platoon identifier |
| `membershipVersion` | unsigned integer | Leader | Monotonically increasing membership revision |

The receiver uses the predecessor's last valid status and its local status to
calculate:

```text
gapM = predecessor.positionM - predecessor.lengthM - follower.positionM
requiredGapM = max(minimumGapM, follower.speedMps * timeHeadwaySeconds)
```

The minimum gap and time headway are test configuration, not certified control
limits.

### UC-01 signals

| Signal | Sender → receiver | Required data | Effect |
|---|---|---|---|
| `JOIN_REQUEST` | Candidate → leader | Common header; `requestId`, `platoonId`, `truckId`, `desiredPosition`, `currentStatus` | Candidate enters `Joining`; leader validates it |
| `JOIN_RESPONSE` | Leader → candidate | `requestId`, `status`, `reason`, `assignedPredecessorId`, `predecessorStatus`, `gapM`, `requiredGapM` | Accepted request proceeds to gap check; rejected candidate returns to `Idle` |
| `JOIN_PENDING` | Leader → current followers | `requestId`, `candidateId`, `assignedPredecessorId`, `targetPosition` | Followers prepare for the pending membership change |
| `JOIN_COMPLETED` | Candidate → leader | `requestId`, `platoonId`, `safeGapConfirmed`, `gapM` | Candidate confirms the assigned gap before membership is committed |
| `MEMBERSHIP_UPDATE` | Leader → candidate and current followers | `requestId`, `membershipVersion`, ordered `{truckId, role, predecessorId}` entries | All recipients adopt the same membership ordering |

Each message also has `protocolVersion`, `messageType`, `senderId`, `receiverId`,
`sequenceNumber`, and `timestampMs`. Sequence numbers are scoped to a
sender/receiver pair. The join simulation rejects stale or out-of-order
messages.

### Join events and states

| Event | State transition | Result |
|---|---|---|
| Candidate sends `JOIN_REQUEST` | `Idle` → `Joining` | Request awaits leader decision |
| Leader sends accepted `JOIN_RESPONSE` | Remains `Joining` | Candidate verifies the assigned safe gap |
| Leader sends rejected `JOIN_RESPONSE` | `Joining` → `Idle` | Membership remains unchanged |
| Candidate sends `JOIN_COMPLETED`; leader commits and broadcasts update | `Joining` → `Following` | Candidate is appended at the tail; membership version increments |
| Gap verification disagrees with leader response | `Joining` → `SafeMode` | No membership update is applied |

### Initial scenario data

For each test scenario record:

- Ordered initial members, roles, IDs, positions, lengths, speeds, acceleration,
  and braking state.
- Candidate vehicle status and desired position (`TAIL` in the first version).
- `minimumGapM`, `timeHeadwaySeconds`, maximum member count, and maximum message
  age.
- The message/event order and whether the gap is safe.
- Expected response, candidate state, final ordered membership, membership
  version, and followers that received updates.

Initial tests cover a safe join, unsafe gap, duplicate truck ID, and full
platoon. Periodic status/heartbeat, emergency, leave, packet-loss, and timeout
scenarios are deferred.
