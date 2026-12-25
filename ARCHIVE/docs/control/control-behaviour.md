# Control Behaviour — Join Admission

The current implementation uses the join state machine only; it does not model
continuous steering, throttle, or braking.

## Candidate state transitions

| Current state | Event/condition | Next state | Action |
|---|---|---|---|
| `Idle` | Candidate starts a join | `Joining` | Send `JOIN_REQUEST` to the leader |
| `Joining` | `JOIN_RESPONSE` is rejected | `Idle` | Keep current membership unchanged |
| `Joining` | Response accepted and candidate gap check passes | `Joining` | Send `JOIN_COMPLETED` |
| `Joining` | Versioned `MEMBERSHIP_UPDATE` includes candidate | `Following` | Adopt the updated predecessor and membership version |
| `Joining` | Local gap check disagrees with leader response | `SafeMode` | Do not commit membership |

## Safe-gap check

Truck positions are front-bumper coordinates increasing in the direction of
travel. For the assigned predecessor:

```text
gapM = predecessor.positionM - predecessor.lengthM - candidate.positionM
requiredGapM = max(minimumGapM, candidate.speedMps * timeHeadwaySeconds)
```

The candidate may confirm completion only when `gapM >= requiredGapM`. The
leader independently evaluates the same initial state before accepting and
checks the completion message before committing the membership update.

Current sample policy values exist only to make the simulation scenarios
deterministic. They are not certified control thresholds. Ongoing gap regulation
and local fallback control are deferred.