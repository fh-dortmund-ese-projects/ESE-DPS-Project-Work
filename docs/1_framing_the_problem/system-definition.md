# Truck Platooning: System Definition

This document defines *what* the such a system must do in real life, its boundaries, the situations it must handle, and the decisions taken so far. 

---

## 1. Purpose

Trucks driving in a close convoy (a *platoon*) save fuel because the following trucks ride in the slipstream of the truck ahead. Air drag grows with the square of speed, and the benefit grows as the gap shrinks. Automated control also reacts in milliseconds rather than the ~1 s of a human driver, and closely spaced trucks use less road space.

**Core tension:** drive as close as possible while never colliding. (Every design decision in this project traces back to this trade-off)

**Goal statement:**
> Follower trucks automatically keep a short, safe distance behind the truck in front, using truck-to-truck (V2V) communication plus onboard sensors, and handle joining, leaving, leadership changes and failures safely, in a platoon that may mix manned and driverless trucks.

---

## 2. Scope

### 2.1 In scope
- Longitudinal control of each truck: speed, gap keeping, braking.
- V2V communication protocol: message set, timing, reliability, basic security.
- Platoon management: discovery, join, leave, deputy selection, succession, handover, split, merge.
- Degraded and fault behaviour: communication loss, truck breakdown, leader loss, driver unavailability.
- A simulation environment: truck dynamics, sensors, radio channel with fault injection, other road users (cut-in cars).
- Concurrent implementation in C++ using pthreads and OpenMP.

### 2.2 Out of scope
- Lateral control (steering, lane changes). Position swaps and lane changes are modelled as **abstract manoeuvres**: protocol steps plus longitudinal gap changes only.
- Map and route knowledge, including automatically opening gaps near on/off ramps.
- Real public-key infrastructure (PKI) for message certificates. It is replaced by a shared-key scheme.
- Real hardware, real radios, real sensor processing (all simulated).
- Roads other than motorways.

---

## 3. System context

Every truck runs the **same software**. Its *role* (leader, deputy, follower) decides its behaviour.

```mermaid
flowchart LR
    subgraph Truck["Platooning software (one instance per truck)"]
        COMM[Communication]
        MGMT[Platoon management]
        CTRL[Longitudinal control]
        SUP[Mode supervisor / safety]
    end

    DRV[Driver<br/>if present] -- opt-in, brake pedal, confirmations --> SUP
    SUP -- alerts, takeover requests --> DRV
    RADAR[Radar / distance sensor] --> CTRL
    SPEED[Speed & acceleration sensors] --> CTRL
    HEALTH[Vehicle diagnostics] --> MGMT
    CTRL -- throttle / brake command --> ACT[Engine & brake actuators]
    COMM <-- V2V radio --> OTHER[Other trucks]
    ROAD[Road & other road users] -. observed via radar .-> RADAR
```

| Inside (designed) | Outside (simulated) |
|---|---|
| Communication logic and protocol | Road (straight, flat motorway) |
| Platoon management (membership, roles) | Drivers (leader driver, follower drivers) |
| Gap controller and mode logic | Engine and brake physics |
| Safety supervisor | Radar, speed and diagnostic sensors |
| | Radio channel (delay, loss, jamming) |
| | Other road users (cut-in cars) |

---

## 4. Key concepts

### 4.1 Roles
| Role | Description |
|---|---|
| **Leader** | Manned truck at the front. Its driver drives. It coordinates membership and maintains the succession list. |
| **Deputy** | First entry of the succession list. Takes over leadership on handover or leader loss. |
| **Follower** | Any other member. Controlled automatically; its driver (if any) does not drive while platooning. |
| **Standalone** | A truck not part of any platoon. |

### 4.2 Mixed fleet
A platoon may contain both **manned** and **driverless** trucks. A manned truck whose driver is asleep or resting counts as driverless *for the time being*.

**Consequence:** a driverless truck cannot simply be "decoupled". Every exit path must give it a destination: **adoption** by another leader, or a **minimal risk manoeuvre (MRM)**, a controlled stop in a safe place.

### 4.3 Capability vs availability
- **Capability** (fairly static): vehicle condition and health, sensor quality, braking performance, driver experience.
- **Availability** (dynamic): driver present, awake, opted in to lead, remaining legal driving time.

A truck is **eligible to lead** only if:

```
eligible = (has driver) & (driver awake) & (driver opted in) & (vehicle healthy + capable)
```

Eligible trucks are ranked by a **score**, combining a *truck score* and a *driver score*.

### 4.4 Succession list
The leader maintains and broadcasts a ranked list of eligible successors: *deputy, 2nd deputy, 3rd...* Because every member always knows who is next, **no election is needed in normal operation**. Dissolving the platoon is the last resort, used only when no one on the list is eligible or reachable.

### 4.5 Platoon envelope
The leader driver drives freely, but the system limits the leader's acceleration and braking to what the **weakest member** can follow. The envelope is recomputed whenever membership changes. Emergency braking is never limited.

### 4.6 Split and merge
Split and merge are the universal mechanisms for cut-ins, mid-platoon breakdowns and leader loss. One mechanism covering several scenarios means fewer special cases to model and verify.

### 4.7 Emergency propagation
Any truck may issue an emergency brake.
- **Emergency braking propagates backwards**, to all trucks behind the sender.
- **Information propagates to all members.** Trucks ahead of the sender slow moderately to keep the platoon together, but do not emergency-brake.

---

## 5. Operating conditions and assumptions

| ID | Assumption |
|---|---|
| AS-01 | Platooning takes place on **motorways only**; platoon mode is entered and left on the motorway. |
| AS-02 | Straight, flat, single-lane road for the simulation. |
| AS-03 | Longitudinal dynamics only. Each truck is modelled as a point mass with a first-order engine/brake lag. |
| AS-04 | The maximum speed is set by regulation for trucks/automated systems (80 km/h for trucks in Germany). |
| AS-05 | The platoon size is **variable**, up to a maximum N_max = 5 trucks, chosen so that single-hop radio covers the whole platoon. |
| AS-06 | Trucks are heterogeneous: braking performance, mass, sensor quality and driver experience differ. |
| AS-07 | The radar measures the distance and relative speed to the vehicle directly ahead. It works unless a fault is injected. |
| AS-08 | The radio channel may delay, lose, or fail to deliver messages, and may be jammed. |
| AS-09 | Vehicle health is self-reported by onboard diagnostics and treated as trustworthy unless plausibility checks fail. |
| AS-10 | Lane changes and position swaps are abstract manoeuvres with a fixed duration of 10 s. |

---

## 6. Scenarios

Priority tiers: **Must** (core), **Should**, **Could** (if time allows). All scenarios are considered in the design; the tiers set the implementation order.

| ID | Scenario | Tier |
|---|---|---|
| SC-01 | **Discovery and join:** a platoon advertises itself; a truck requests to join; the leader checks eligibility and condition, accepts, and assigns a position; the truck closes the gap. | Must |
| SC-02 | **Steady cruise:** the platoon holds its gaps at constant speed. | Must |
| SC-03 | **Leader brakes hard:** all trucks brake safely; the disturbance does not grow down the platoon (string stability). | Must |
| SC-04 | **Communication loss and recovery:** a follower loses V2V, falls back to radar-only following with a larger gap, and recovers when the link returns. | Must |
| SC-05 | **Planned leave (follower):** a truck leaves the platoon, and the gap closes behind it. A sleeping driver is woken in time to take over. | Must |
| SC-06 | **Deputy selection:** a deputy is selected or replaced when membership or availability changes. | Must |
| SC-07 | **Planned leader handover:** the leader requests a switch (e.g. tiredness); the deputy's driver confirms; leadership transfers without ever having two or zero leaders. | Must |
| SC-08 | **Leader loss:** the leader goes silent or fails; the deputy takes over, or the MRM is performed if no successor is eligible. | Must |
| SC-09 | **Emergency brake from mid-platoon:** a follower brakes (driver brake pedal, fault, hard cut-in); the trucks behind react, and the trucks ahead are informed. | Must |
| SC-10 | **Car cuts in:** the gap opens, the truck behind follows the car by radar only, and the gap is widened to allow overtaking. If the car stays too long, the platoon splits. | Should |
| SC-11 | **Mid-platoon breakdown:** the failed truck leaves; the trucks behind form platoon B under the best eligible leader and merge back with platoon A. If none is eligible, platoon B performs the MRM. | Should |
| SC-12 | **Leader and deputy lost together:** succession passes to the next eligible truck on the list; if none, the platoon dissolves (manned trucks) or performs the MRM (driverless trucks). | Should |
| SC-13 | **Deputy repositioning:** the deputy is moved to position 2 by an abstract position-swap manoeuvre. | Should |
| SC-14 | **Leader driver becomes unresponsive:** drowsiness leads to an alert and a handover request; unresponsiveness leads to the MRM. | Should |
| SC-15 | **Unauthorised join or spoofed/implausible message:** the message is rejected, and the event is logged. | Should |
| SC-16 | **Vehicle health degrades mid-trip:** the truck is asked to leave (or performs the MRM if driverless and no adoption is possible). | Should |
| SC-17 | **Distributed leader election** when no succession entry is reachable (e.g. Bully algorithm). | Could |
| SC-18 | **Leader rotation** for fuel-cost fairness. | Could |
| SC-19 | **Multi-hop relay** for long platoons. | Could |

---

## 7. Requirements

Numbers are starting values (§10.1) to be justified by analysis or simulation. Each requirement will be traced to a model element, code, and a test (see §11).

### 7.1 Membership and discovery
| ID | Requirement | Tier |
|---|---|---|
| FR-01 | The leader shall periodically broadcast an advertisement containing the platoon ID, direction, speed, number of members, free slots and minimum entry requirements. | Must |
| FR-02 | A standalone truck shall join only after an explicit join request and acceptance by the leader. | Must |
| FR-03 | The leader shall reject join requests from trucks that fail the eligibility or vehicle-health check, or when the platoon has N_max members. | Must |
| FR-04 | The leader shall assign the joining truck's position, taking braking capability into account (weaker-braking trucks further back). | Should |
| FR-05 | Every member shall report its vehicle health in each heartbeat; a member whose health degrades below threshold (a critical diagnostic fault, or health score below 60 %) **[proposed]** shall be asked to leave. | Should |
| FR-06 | A truck shall be able to leave the platoon through a deliberate leave request, after which the gap behind it closes. | Must |
| FR-07 | The leader shall maintain a membership list and broadcast it to all members after each change. | Must |

### 7.2 Leadership and succession
| ID | Requirement | Tier |
|---|---|---|
| FR-10 | The leader shall maintain a ranked succession list of eligible trucks (§4.3) and broadcast it with the membership list. | Must |
| FR-11 | A deputy shall be selected when the second truck joins, when the leader leaves, when the current deputy becomes ineligible, and when a new candidate's score exceeds the deputy's by at least a hysteresis margin of 10 % of the score. | Must |
| FR-12 | A planned handover shall complete only after the deputy's driver actively confirms readiness. | Must |
| FR-13 | At no time shall two trucks act as leader of the same platoon, and leaderless time shall not exceed T_leaderless = 1 s. | Must |
| FR-14 | On leader loss (no leader heartbeat for T_leader_timeout = 500 ms), the highest-ranked reachable successor shall take over. | Must |
| FR-15 | A leader shall not leave while the platoon contains driverless members and no eligible successor exists; it must first hand them over to another platoon or bring the platoon to a safe stopping place. | Must |
| FR-16 | Drivers shall be able to opt in or out of being leader-eligible. | Should |
| FR-17 | Remaining legal driving time shall be part of leader eligibility. | Should |
| FR-18 | The deputy shall be moved to position 2 after selection. If it brakes worse than the truck behind it, that truck's gap shall be enlarged in proportion to the braking difference **[proposed]** (OP-01). | Should |

### 7.3 Driving and control
| ID | Requirement | Tier |
|---|---|---|
| FR-20 | Each follower shall keep a target time gap h_CACC = 0.6 s behind its predecessor while V2V data is valid. | Must |
| FR-21 | Followers shall use the predecessor's broadcast acceleration as a feedforward term in their gap controller. | Must |
| FR-22 | The leader's acceleration and braking shall be limited to the platoon envelope (§4.5), except in emergencies. | Should |
| FR-23 | While platooning, a follower's driver shall not drive the truck. | Must |
| FR-24 | The platoon speed shall never exceed the regulatory maximum v_max. | Must |

### 7.4 Safety
| ID | Requirement | Tier |
|---|---|---|
| SR-01 | No follower shall come closer than d_min = 5 m to its predecessor, **even under total communication loss**. Radar-based protection shall never depend on the radio. | Must |
| SR-02 | When V2V data from the predecessor is invalid or stale, the follower shall switch to radar-only following (ACC) and smoothly widen its gap to h_ACC = 1.5 s. | Must |
| SR-03 | Any truck shall be able to issue an emergency brake; all trucks behind it shall brake; trucks ahead shall be informed. | Must |
| SR-04 | Pressing the brake pedal in a follower truck shall brake immediately, issue an emergency message to the trucks behind, and decouple the truck from the platoon **[proposed]**. This replaces the initial "5-second brake hold" proposal. | Must |
| SR-05 | A driverless truck shall never be left without a leader: it shall be adopted by another platoon or perform an MRM. | Must |
| SR-06 | A braking disturbance shall not grow as it propagates down the platoon (string stability), in both CACC and ACC modes. | Must |
| SR-07 | The leader truck shall monitor its driver's attention; unresponsiveness shall trigger an MRM of the whole platoon. | Should |
| SR-08 | A sleeping follower driver who must take over (e.g. exit approaching) shall be alerted at least T_takeover = 10 s in advance. | Should |

### 7.5 Communication and timing
| ID | Requirement | Tier |
|---|---|---|
| CR-01 | Each truck shall broadcast its state (ID, position in platoon, sequence number, timestamp, position, speed, actual and commanded acceleration, brake status, health) every 50 ms. | Must |
| CR-02 | Event messages (join, leave, handover, split, merge, emergency) shall be acknowledged, retransmitted on timeout, and abandoned after a maximum number of retries (ACK timeout 100 ms, 3 retries). | Must |
| CR-03 | Loss of a predecessor's state messages shall be detected within 3 missed periods (150 ms). | Must |
| CR-04 | Every waiting state in the protocol shall have a timeout. | Must |
| CR-05 | The maximum platoon size shall be chosen so that single-hop broadcast reaches every member. | Must |

### 7.6 Security and privacy
| ID | Requirement | Tier |
|---|---|---|
| SE-01 | All messages shall carry a message authentication code (HMAC with a shared key); unauthenticated messages shall be discarded. | Should |
| SE-02 | Messages with old timestamps or repeated sequence numbers shall be discarded (replay protection). | Must |
| SE-03 | Received V2V data shall be checked for plausibility against the truck's own radar; implausible data shall be treated as invalid (SR-02 applies). | Should |
| SE-04 | Driver-related data (driver score, availability) shall be limited to what eligibility requires (data minimisation, GDPR). | Should |

---

### 8 Timeline
| When | Goal |
|---|---|
| **1 Dec 2026** | Sprint review: this system definition, architecture sketch, team split, plan |
| 2–14 Dec | Models: message spec, state machines, control design (tuned in simulation) |
| 15 Dec – 4 Jan | Pure functional C++ implementation, Must-tier scenarios working |
| 5–18 Jan | pthreads/OpenMP refinement, fault injection, Should-tier scenarios |
| 19–25 Jan | Verification against requirements, result plots |
| 26–31 Jan | Paper (16 pages, IEEE format) polish, presentation (15–30 min + 5 min discussion), buffer |
| **31 Jan 2027** | Final deadline: GitHub repository, paper, presentation |

