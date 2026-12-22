# System Requirements — UC-01 Join Platoon (Initial Simulation)

## Scope

This increment implements the sequential join exchange for a simulated platoon.
The executable uses JSON over UDP sockets bound only to `127.0.0.1`; it must not
be connected to real vehicles or controllers.

## Functional requirements

| ID | Requirement |
|---|---|
| JOIN-01 | A candidate in `Idle` shall send a `JOIN_REQUEST` to the platoon leader and enter `Joining`. |
| JOIN-02 | The request shall identify the protocol version, sender, receiver, sequence, timestamp, request, platoon, candidate, desired tail position, and candidate vehicle status. |
| JOIN-03 | The leader shall reject a duplicate truck ID, a full platoon, an unsupported insertion position, or an unsafe tail gap without changing membership. |
| JOIN-04 | For a valid request, the leader shall select the current tail as the candidate's predecessor and return a `JOIN_RESPONSE` with the decision and gap data. |
| JOIN-05 | The leader shall send `JOIN_PENDING` to current followers before committing an accepted join. |
| JOIN-06 | The candidate shall independently verify the predecessor status and required gap, then send `JOIN_COMPLETED` only when the check succeeds. |
| JOIN-07 | The leader shall append the candidate only after receiving a valid `JOIN_COMPLETED`, increment the membership version, and broadcast `MEMBERSHIP_UPDATE` to current members and the candidate. |
| JOIN-08 | Every recipient of the membership update shall receive the same ordered member list and predecessor assignments. |
| JOIN-09 | A rejected candidate shall return to `Idle`; rejected requests shall leave the membership list and version unchanged. |
| JOIN-10 | The receiver shall validate protocol version, sender/receiver IDs, message type, sequence number, timestamp freshness, and required payload fields. |

## Initial join policy

The simulation defines position as a longitudinal front-bumper coordinate that
increases in the direction of travel. It computes:

```text
gapM = predecessor.positionM - predecessor.lengthM - candidate.positionM
requiredGapM = max(minimumGapM, candidate.speedMps * timeHeadwaySeconds)
```

The sample policy values are test inputs only; they are not real-world safety
limits. The policy must be replaced with project-approved requirements before
any broader control simulation is attempted.

## Deferred requirements

Periodic status/heartbeat exchange, retransmission, timeout-to-SafeMode behavior,
leave requests, emergency handling, continuous vehicle dynamics, Pthreads,
OpenMP, and FreeRTOS are outside this first implementation.