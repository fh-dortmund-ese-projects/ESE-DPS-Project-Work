# Truck Platooning: Requirements Specification


This document refines the group-discussed requirements into a verifiable specification: one testable statement per requirement, a rationale, a trace to stakeholder needs and scenarios, a priority tier, a verification method and a measurable pass criterion. Pass criteria are written so that tests can be written before the code (TDD).

---

## 1. Conventions

### 1.1 Requirement attributes
| Attribute | Meaning |
|---|---|
| **ID** | Stable identifier. Step 0 IDs are kept; new requirements get new numbers. |
| **Requirement** | One "shall" statement, one testable thing. |
| **Rationale** | Why the requirement exists. |
| **Trace** | Stakeholder need(s) (SN) and scenario(s) (SC) it comes from. |
| **Tier** | Must / Should / Could, as in Step 0. |
| **Verification** | T = Test, A = Analysis, I = Inspection, D = Demonstration. Tests carry a level: U = unit, C = component/interface, S = system scenario in simulation. |
| **Pass criterion** | Measurable condition that the verification must show. |

### 1.2 Categories
| Prefix | Category |
|---|---|
| SN | Stakeholder need |
| FR | Functional requirement |
| PR | Performance requirement (numeric limits taken out of FR/SR text) |
| SR | Safety requirement |
| CR | Communication and timing requirement |
| SE | Security and privacy requirement |

---

## 2. Stakeholder needs

| ID | Need |
|---|---|
| SN-01 | **Efficiency:** trucks follow closer than a human driver safely could. |
| SN-02 | **Safety:** no collision inside the platoon in any situation, including radio failure. |
| SN-03 | **Flexibility:** trucks join and leave on the road; platoon size varies; manned and driverless trucks mix. |
| SN-04 | **Continuity:** the platoon survives losing any one truck, including the leader; a driverless truck is never abandoned. |
| SN-05 | **Human control:** drivers can always override, are warned in time to take over, and choose whether to lead. |
| SN-06 | **Trust:** only authorised trucks take part; forged or replayed messages have no effect. |
| SN-07 | **Compliance:** speed limits, driving-time rules and GDPR are respected. |
| SN-08 | **Feasibility:** the system runs and can be verified as a C++ pthreads/OpenMP simulation with schedulable real-time tasks. |

---

## 3. Functional requirements (FR)

### 3.1 Membership and discovery

| ID | Requirement | Rationale | Trace | Tier | Verif. | Pass criterion |
|---|---|---|---|---|---|---|
| FR-01 | The leader shall broadcast a `PLATOON_ADVERT` every T_adv = 1 s containing platoon ID, direction, speed, member count, free slots and minimum entry requirements. | A standalone truck needs to find a platoon and know whether it may join. | SN-03; SC-01 | Must | T-U, T-S | A standalone truck in range receives an advert with all six fields at least once per 1.1 s. |
| FR-02 | A standalone truck shall enter the platoon only after sending `JOIN_REQ` and receiving `JOIN_ACCEPT` from that platoon's leader. | Membership is leader-controlled (D-09). | SN-03, SN-06; SC-01, SC-15 | Must | T-U, T-C | (a) Normal handshake ends in MEMBER. (b) A `JOIN_ACCEPT` without a prior `JOIN_REQ`, or from a non-leader, leaves the truck STANDALONE. |
| FR-03 | The leader shall reject a join request if the requester fails the eligibility or vehicle-health check, or if the platoon already has N_max members. | Unhealthy trucks endanger the platoon (D-10); size is capped for radio coverage (CR-05). | SN-02, SN-03; SC-01 | Must | T-U | Each of the three conditions alone produces `JOIN_REJECT` with the matching reason code. |
| FR-04 | The leader shall assign a joining truck a position such that no truck brakes worse than the truck directly behind it, except for the deputy at position 2 (FR-18). | A truck that brakes better than its predecessor cannot hit it under full braking. | SN-02; SC-01 | Should | T-U | For random member sets, the computed order satisfies the braking-order rule. |
| FR-05 | The leader shall send `LEAVE_REQ` to a member within 1 s of that member reporting a critical diagnostic fault or a health score below 60 %. | Health is checked continuously, not only at join (D-10). | SN-02; SC-16 | Should | T-U, T-S | Injected health drop → `LEAVE_REQ` within 1 s; health 61 % → no request. |
| FR-06 | A member shall be able to leave the platoon by a deliberate leave request; the truck behind it shall then close the gap to its new predecessor. | Planned exit, e.g. at the driver's destination. | SN-03; SC-05 | Must | T-S | Leaver removed from membership list; truck behind reaches its target gap (PR-01) after the exit. |
| FR-07 | The leader shall broadcast the membership list after every membership change. | All members must agree on who is in the platoon and in which order. | SN-03, SN-04; SC-01, SC-05 | Must | T-C | After a join or leave, all members hold identical lists within 500 ms. |
| FR-08 | Two platoons in the same lane shall be able to merge into one when the combined size does not exceed N_max; the front platoon's leader leads the result. | Reunites a platoon after a split (D-11). | SN-03, SN-04; SC-11 | Should | T-S | Merge of 2 + 2 trucks gives one platoon of 4 with one leader and a consistent list; 3 + 3 is refused. |
| FR-09 | The leader shall be able to split the platoon at a given position; the trucks behind the split shall form a new platoon led by the highest-ranked eligible truck among them, or perform an MRM if none is eligible. | One mechanism for cut-in, breakdown and leader loss (§4.6). | SN-04; SC-10, SC-11 | Should | T-U, T-S | Split of 5 at position 3 gives platoons of 2 and 3, each with exactly one leader; with no eligible truck behind, the rear group performs the MRM. |

### 3.2 Leadership and succession

| ID | Requirement | Rationale | Trace | Tier | Verif. | Pass criterion |
|---|---|---|---|---|---|---|
| FR-10 | The leader shall maintain a succession list of eligible trucks ranked by leader score (§10.1 of Step 0) and broadcast it with the membership list. | Every member knows who is next, so no election is needed (D-01). | SN-04; SC-06 | Must | T-U | List contains only eligible trucks, ordered by descending score; ties broken by lower truck ID. |
| FR-11 | The leader shall select a new deputy when the second truck joins, when the deputy becomes ineligible or leaves, and when another candidate's score exceeds the deputy's by at least 10 %. | Event-driven selection with hysteresis avoids reshuffling (D-05). | SN-04; SC-06 | Must | T-U | Each trigger causes reselection; a candidate 9 % better does not. |
| FR-12 | A planned handover shall complete only after the deputy's driver confirms readiness; without confirmation within 30 s the handover is aborted and the current leader stays. | A driver must not become leader unknowingly. | SN-05; SC-07 | Must | T-C | Confirmation → `HANDOVER_DONE`; no confirmation → abort after 30 s, leader unchanged. |
| FR-13 | A platoon shall never have more than one truck in the LEADER role. | Two leaders would issue conflicting commands. | SN-02, SN-04; SC-07, SC-08, SC-12 | Must | A, T-S | Model check (or exhaustive state test) of the handover protocol finds no state with two leaders; no run in the fault-injection sweep shows two leaders. |
| FR-14 | When no leader heartbeat arrives for T_leader_timeout, the highest-ranked reachable truck on the succession list shall take over leadership. | Leader loss must not leave the platoon leaderless (SN-04). | SN-04; SC-08, SC-12 | Must | T-S | Leader killed → deputy becomes leader; leader and deputy killed → second on list becomes leader. |
| FR-15 | A leader shall not leave the platoon while it contains driverless members and no eligible successor exists. | Driverless trucks must never be abandoned (SR-05). | SN-04; SC-05, SC-12 | Must | T-U | Leave request refused in that configuration; accepted once an eligible successor exists. |
| FR-16 | A driver shall be able to opt in or out of being leader-eligible. | Leading is a choice of the driver (SN-05). | SN-05; SC-06 | Should | T-U | Opt-out removes the truck from the succession list in the next broadcast. |
| FR-17 | Leader eligibility shall require remaining legal driving time greater than zero. | Driving-time regulation (SN-07). | SN-07; SC-06, SC-07 | Should | T-U | Truck with 0 min remaining is ineligible; with 1 min it is eligible. |
| FR-18 | After selection, the deputy shall be moved to position 2; if it brakes worse than the truck behind it, that truck's target gap shall be enlarged in proportion to the braking difference. | On leader loss the deputy is already at the front (D-17). | SN-02, SN-04; SC-13 | Should | T-U, T-S | Deputy at position 2 after the 10 s swap; gap of the truck behind increased by the computed amount. |
| FR-19 | Every truck shall be able to perform a minimal risk manoeuvre (MRM): a controlled deceleration to standstill at a safe place (abstract manoeuvre). | Last-resort exit for driverless trucks and unresponsive leaders. | SN-02, SN-04; SC-08, SC-11, SC-12, SC-14 | Must | T-S | On MRM command, the truck stops within the PR limits and SR-01 holds throughout. |

### 3.3 Driving and control
| ID | Requirement | Rationale | Trace | Tier | Verif. | Pass criterion |
|---|---|---|---|---|---|---|
| FR-20 | While V2V data from its predecessor is valid, each follower shall control its gap to the CACC target h_CACC · v + d_min. | Short gaps give the fuel saving (SN-01). | SN-01; SC-02 | Must | T-S | See PR-01. |
| FR-21 | Followers shall use the predecessor's broadcast acceleration as a feedforward term in the gap controller. | Feedforward makes short gaps string-stable (D-18). | SN-01, SN-02; SC-03 | Must | T-U, I | Unit test: controller output changes with predecessor acceleration at zero gap error; code inspection confirms the term. |
| FR-22 | The leader's acceleration and deceleration shall be limited to the platoon envelope (the weakest member's capability), except in emergency braking. | The weakest truck must always be able to follow (D-07). | SN-02; SC-02, SC-03 | Should | T-U | Leader driver demands 3 m/s² with envelope 2 m/s² → 2 m/s² applied; emergency brake not limited. |
| FR-23 | While platooning, a follower shall ignore its driver's throttle input; the brake pedal is the only driver input acted on (SR-04). | Clear separation between automation and manual driving (D-08). | SN-05; SC-02, SC-09 | Must | T-U | Throttle input changes nothing; brake pedal triggers SR-04. |
| FR-24 | The platoon's set speed shall never exceed v_max. | Regulation (AS-04). | SN-07; SC-02 | Must | T-U | Leader demand of 90 km/h is limited to 80 km/h. |
| FR-25 | When a follower's radar measures a distance shorter than the V2V-derived distance to its predecessor by more than 5 m, it shall treat this as a cut-in: follow the intruding vehicle by radar (ACC) and widen the gap; if the cut-in lasts longer than T_cutin = 30 s, the platoon shall split at that position. | A cut-in is a local loss of the predecessor link (D-12). | SN-02, SN-04; SC-10 | Should | T-S | Simulated car cut-in → ACC mode within one control period; car leaves after 20 s → back to CACC; car stays 30 s → split (FR-09). |
| FR-26 | When no truck on the succession list is reachable but at least two eligible trucks remain connected, they shall elect exactly one leader by a distributed election (Bully algorithm). | Fallback when the succession list fails (D-01, D-19). | SN-04; SC-17 | Could | A, T-S | Model check: exactly one leader elected in every interleaving; simulation: 3 eligible trucks with list unreachable → one leader within 2 s. |
| FR-27 | Leadership shall rotate among eligible trucks by planned handover (FR-12) every T_rot = 30 min. | The leader gets no slipstream benefit; rotation shares the fuel cost. | SN-01; SC-18 | Could | T-S | 2 h run with 3 eligible trucks: each leads at least once; no handover without confirmation. |

---

## 4. Performance requirements (PR)

| ID | Requirement | Rationale | Trace | Tier | Verif. | Pass criterion |
|---|---|---|---|---|---|---|
| PR-01 | In steady cruise with valid V2V, each follower's gap error shall stay within ±10 % of its CACC target (FR-20). | Defines "keeps the gap" measurably. At 80 km/h the target is 18.3 m, so ±1.8 m. | SN-01; SC-02 | Must | T-S | 5-truck platoon at 80 km/h, after 30 s settling: max \|gap error\| ≤ 10 % of target over 120 s, with 5 % random packet loss. |
| PR-02 | After a switch to ACC fallback (SR-02), the follower shall reach the h_ACC gap within 30 s, decelerating by no more than 1 m/s² while doing so. | Widening must be smooth, not a brake shock that disturbs the trucks behind. | SN-02; SC-04 | Must | T-S | V2V cut at 80 km/h: gap ≥ 0.9 × h_ACC target within 30 s; peak deceleration of the widening ≤ 1 m/s². |
| PR-03 | After a join, a leave or a return from ACC to CACC, the follower shall reach its target gap (±10 %) within 60 s, with acceleration magnitude ≤ 1 m/s². | Gap changes must be comfortable and predictable. | SN-01, SN-03; SC-01, SC-04, SC-05 | Should | T-S | Measured settling time ≤ 60 s and \|a\| ≤ 1 m/s² in each of the three cases. |
| PR-04 | Leaderless time (last leader heartbeat to the new leader's first heartbeat) shall not exceed T_leaderless = 1 s. | Was the second half of FR-13. Bounds how long the platoon drives without coordination. | SN-04; SC-08, SC-12 | Must | T-S | Leader killed in 50 runs with random timing: max leaderless time ≤ 1 s. |
| PR-05 | A minimal risk manoeuvre (FR-19) shall decelerate at a_MRM = 2 m/s² (±0.2) to standstill, with jerk ≤ 2 m/s³. | Firm enough to stop in ~11 s from 80 km/h, gentle enough not to provoke rear-end risk from outside traffic. | SN-02; SC-08, SC-11, SC-14 | Must | T-S | Measured deceleration and jerk within limits; full stop reached. |
| PR-06 | Trucks ahead of an emergency-braking truck shall decelerate by no more than 2 m/s² in response (SR-03). | They must slow to keep the platoon together but must not emergency-brake in front of others (D-14). | SN-02; SC-09 | Must | T-S | Truck 3 of 5 emergency-brakes: trucks 1–2 peak deceleration ≤ 2 m/s². |
| PR-07 | The OpenMP parameter sweep (≥ 100 simulation runs) shall achieve a speedup of at least 2.5 on 4 cores over the sequential version. | DPS Task 3 asks for a sequential vs pthreads vs OpenMP comparison. | SN-08 | Should | T, A | Measured wall-clock speedup ≥ 2.5; Amdahl analysis explains the gap to 4. |

## 5. Safety requirements (SR)

| ID | Requirement | Rationale | Trace | Tier | Verif. | Pass criterion |
|---|---|---|---|---|---|---|
| SR-01 | No follower shall come closer than d_min = 5 m to its predecessor, in any mode and even under total communication loss. | The top safety goal; radar protection must never depend on the radio. | SN-02; SC-03, SC-04, SC-09, SC-10 | Must | A, T-S | Worst-case braking analysis shows margin ≥ 0; minimum distance ≥ 5 m in every run of the fault-injection sweep (0–100 % loss, leader braking at its maximum). |
| SR-02 | When V2V data from the predecessor is invalid or stale (CR-03, SE-01..03), the follower shall switch to radar-only following (ACC) and widen its gap to h_ACC = 1.5 s (PR-02). | ACC without feedforward needs a longer gap to stay safe and string-stable. | SN-02; SC-04, SC-15 | Must | T-U, T-S | Mode = ACC within one control period of the staleness flag; gap behaviour meets PR-02. |
| SR-03 | Any truck shall be able to issue an emergency brake; every truck behind it shall brake at its maximum, and every truck ahead shall be informed (PR-06). | Hazards can appear anywhere in the platoon (D-14). | SN-02; SC-03, SC-09 | Must | T-S | Emergency from truck 3 of 5: trucks 4–5 at maximum braking within CR-06 latency; trucks 1–2 receive it and obey PR-06. |
| SR-04 | Pressing the brake pedal in a follower shall brake immediately, send `EMERGENCY_BRAKE` to the trucks behind, and decouple the truck from the platoon. | The driver's override must never be delayed (replaces the 5 s brake hold). | SN-02, SN-05; SC-09 | Must | T-U, T-S | Brake command within the same control period; emergency message sent; truck leaves the platoon (manual mode). |
| SR-05 | A driverless truck shall never be without a leader for longer than T_leaderless: it shall be led by a successor, adopted by another platoon, or perform an MRM. | Driverless trucks have no human fallback (§4.2). | SN-04; SC-08, SC-11, SC-12, SC-16 | Must | A, T-S | State-machine analysis: every path out of "no leader" for a driverless truck ends in LEADER-assigned or MRM within 1 s; confirmed in all scenario runs. |
| SR-06 | A deceleration disturbance shall not grow as it propagates down the platoon (string stability), in CACC with up to 10 % packet loss and in ACC. | Growth means the last truck brakes hardest and may collide. | SN-01, SN-02; SC-03 | Must | A, T-S | Analysis: \|G(jω)\| ≤ 1 for all ω for both controllers. Simulation: leader brakes 80→50 km/h at 3 m/s²; peak deceleration of truck i+1 ≤ peak of truck i for all i. |
| SR-07 | The leader truck shall monitor its driver's attention: drowsiness shall trigger an alert and a handover request; no response within 10 s of the alert shall trigger an MRM of the whole platoon. | A manned leader is the platoon's driver; losing them silently is the worst case. | SN-02, SN-05; SC-14 | Should | T-S | Injected drowsiness → alert + `HANDOVER_REQ`; injected unresponsiveness → MRM after 10 s. |
| SR-08 | A follower driver who must take over (e.g. exit approaching) shall be alerted at least T_takeover = 10 s before decoupling; without confirmation, the truck shall stay in the platoon. | An unprepared driver must never be handed a moving truck. Missing an exit is the safe failure. | SN-05; SC-05 | Should | T-S | Alert ≥ 10 s before decoupling; no confirmation → truck still a member after the planned exit point. |
| SR-09 | Independent of V2V and of control mode, each follower shall brake at its maximum when its radar time-to-collision falls below TTC_crit = 1.5 s or its distance falls below d_min + 2 m. | The mechanism that guarantees SR-01 when everything else fails. Derived from SR-01. | SN-02; SC-03, SC-04, SC-10 | Must | T-U, T-S | Unit tests at the thresholds; system test with V2V fully jammed and leader braking at maximum: SR-01 holds. |
| SR-10 | The safety supervisor shall detect a control task that has not produced a new command for 2 periods (100 ms), command safe braking and send `FAULT_NOTICE`. | A stuck or crashed control thread must not leave an old throttle command active. | SN-02, SN-08 | Should | T-C | Control thread stalled by fault injection → braking command and `FAULT_NOTICE` within 100 ms. |
| SR-11 | On radar failure, a follower shall widen its gap to h_ACC using V2V data and report a critical fault (leading to FR-05); if V2V is also invalid, it shall perform an emergency brake. | Without radar, SR-09 is gone, so the truck must leave; without both, it is blind. | SN-02; SC-16 | Should | T-S | Radar fault → gap widened + `FAULT_NOTICE` + `LEAVE_REQ` from leader; radar + V2V fault → emergency brake. |

## 6. Communication and timing requirements (CR)

| ID | Requirement | Rationale | Trace | Tier | Verif. | Pass criterion |
|---|---|---|---|---|---|---|
| CR-01 | Each truck shall broadcast a `STATE` message every 50 ms (jitter ≤ 5 ms) containing ID, platoon position, sequence number, timestamp, position, speed, actual and commanded acceleration, brake status, health and role. | The control loop and staleness detection depend on a steady data stream. | SN-01, SN-02; SC-02 | Must | T-U, T-C | Serialisation round-trip keeps all fields; measured periods 50 ± 5 ms over 60 s. |
| CR-02 | Event messages (join, leave, handover, split, merge, gap change) shall be acknowledged, retransmitted after 100 ms without ACK, and reported as failed after 3 retries. | Events change shared state and must not be lost silently. | SN-03, SN-04 | Must | T-C | With the receiver silenced: exactly 3 retransmissions at 100 ms intervals, then a failure event to the protocol. |
| CR-03 | Loss of the predecessor's `STATE` messages shall be detected within 150 ms (3 missed periods). | Triggers SR-02 fast enough for a 0.6 s time gap. | SN-02; SC-04 | Must | T-U | Stream stopped at t → stale flag set at t + 150 ms (±1 period). |
| CR-04 | Every waiting state in every protocol state machine shall have a timeout transition. | Prevents deadlock when a message is lost. | SN-04 | Must | I, T-U | Model inspection: no waiting state without timeout; unit test drives each timeout. |
| CR-05 | N_max shall be chosen so that single-hop broadcast reaches every member. | Avoids per-hop delay on emergencies (D-13). | SN-02; AS-05 | Must | A | Platoon length at N_max (≈160 m) ≤ 50 % of assumed radio range (300 m). |
| CR-06 | `EMERGENCY_BRAKE` shall be sent at once (not on the next 50 ms tick), repeated 3 times at 10 ms intervals without waiting for ACKs, and every receiver behind the sender shall command maximum braking within 100 ms of the event at the sender. | An ACK round trip would cost 100 ms; repetition covers loss instead. | SN-02; SC-03, SC-09 | Must | T-C, T-S | Measured event-to-brake latency ≤ 100 ms at all trucks behind, with 10 % packet loss. |
| CR-07 | The software of each truck shall consist of real-time tasks with the following periods (T) and relative deadlines (D): control T = 50 ms, D = 20 ms; state TX T = 50 ms, D = 10 ms; safety supervisor T = 50 ms, D = 50 ms; platoon management T = 100 ms, D = 100 ms; RX handling sporadic, min. inter-arrival 10 ms, D = 10 ms; emergency handling sporadic, D = 5 ms. | Turns the timing needs of FR/SR/CR into a task set that can be scheduled (ESE Task 3). | SN-08; SN-02 | Must | A, I | Task set documented with periods, deadlines and measured WCETs. |
| CR-08 | The task set of CR-07 shall be schedulable under RMS (and EDF), with total CPU utilisation ≤ 70 %, and shall show no deadline miss at run time. | Proves the timing requirements hold, not just hope they do. | SN-08 | Must | A, T-S | Schedulability analysis (e.g. SimSo/Cheddar) passes; deadline-miss counter = 0 over a 10 min run. |
| CR-09 | Truck clocks shall be synchronised to within 5 ms. | Timestamps are used for replay protection (SE-02) and staleness checks. In reality GNSS time; in the simulation a clock-sync algorithm (e.g. Cristian) is implemented. | SN-06, SN-08 | Should | T-C | With injected clock drift, measured offset after sync ≤ 5 ms. |
| CR-10 | If N_max is raised beyond single-hop coverage, members shall relay emergency messages to the trucks behind them, adding at most 10 ms per hop. | Long platoons would need multi-hop (D-13). | SN-02; SC-19 | Could | T-C | Relay chain of 3 hops: end-to-end emergency latency ≤ CR-06 limit + 30 ms. |

## 7. Security and privacy requirements (SE)

| ID | Requirement | Rationale | Trace | Tier | Verif. | Pass criterion |
|---|---|---|---|---|---|---|
| SE-01 | Every message shall carry an HMAC-SHA256 computed with the platoon's shared key; messages with a missing or wrong HMAC shall be discarded. | Authenticity matters, not secrecy (D-15). | SN-06; SC-15 | Should | T-U | One flipped byte or a wrong key → message discarded; valid message accepted. |
| SE-02 | Messages whose timestamp is older than 200 ms, or whose sequence number is not greater than the last one accepted from that sender, shall be discarded. | Replay protection. 200 ms covers clock offset (CR-09) plus channel delay. | SN-06; SC-15 | Must | T-U | Replayed message and message 250 ms old → discarded; fresh message accepted. |
| SE-03 | Received V2V data shall be checked against the truck's own radar: a predecessor speed differing from the radar-derived speed by more than 2 m/s, or a radar distance longer than the V2V-derived distance by more than 5 m, shall mark the data invalid (SR-02). A radar distance shorter by more than 5 m is a cut-in (FR-25). | A valid HMAC does not prove the content is true (faulty sender). | SN-02, SN-06; SC-15 | Should | T-U | Each threshold case produces the right outcome (valid / invalid / cut-in). |
| SE-04 | Shared driver data shall be limited to the eligibility flag and the driver score; no driver identity shall be transmitted or logged. | Data minimisation (GDPR). | SN-07 | Should | I | Inspection of the message specification and log format. |
| SE-05 | Every discarded or rejected message shall be logged with time, claimed sender and reason. | Detecting attacks needs evidence; SC-15 requires logging. | SN-06; SC-15 | Should | T-U | Each discard path writes one log entry with the three fields. |



## 8. Summary

| Category | Count | Must | Should | Could |
|---|---|---|---|---|
| Stakeholder needs (SN) | 8 | | | |
| Functional (FR) | 27 | 16 | 9 | 2 |
| Performance (PR) | 7 | 5 | 2 | 0 |
| Safety (SR) | 11 | 7 | 4 | 0 |
| Communication / timing (CR) | 10 | 8 | 1 | 1 |
| Security / privacy (SE) | 5 | 1 | 4 | 0 |
| **System requirements** | **60** | **37** | **20** | **3** |

---

## 9. Traceability matrix

| Req | Tier | Needs | Scenarios | Component | Verif. | Tests / analyses |
|---|---|---|---|---|---|---|
| FR-01 | Must | SN-03 | SC-01 | MGMT | T-U, T-S | TC-FR-01-U, TC-FR-01-S |
| FR-02 | Must | SN-03, SN-06 | SC-01, SC-15 | MGMT | T-U, T-C | TC-FR-02-U, TC-FR-02-C |
| FR-03 | Must | SN-02, SN-03 | SC-01 | MGMT | T-U | TC-FR-03-U |
| FR-04 | Should | SN-02 | SC-01 | MGMT | T-U | TC-FR-04-U |
| FR-05 | Should | SN-02 | SC-16 | MGMT | T-U, T-S | TC-FR-05-U, TC-FR-05-S |
| FR-06 | Must | SN-03 | SC-05 | MGMT, CTRL | T-S | TC-FR-06-S |
| FR-07 | Must | SN-03, SN-04 | SC-01, SC-05 | MGMT | T-C | TC-FR-07-C |
| FR-08 | Should | SN-03, SN-04 | SC-11 | MGMT | T-S | TC-FR-08-S |
| FR-09 | Should | SN-04 | SC-10, SC-11 | MGMT | T-U, T-S | TC-FR-09-U, TC-FR-09-S |
| FR-10 | Must | SN-04 | SC-06 | MGMT | T-U | TC-FR-10-U |
| FR-11 | Must | SN-04 | SC-06 | MGMT | T-U | TC-FR-11-U |
| FR-12 | Must | SN-05 | SC-07 | MGMT | T-C | TC-FR-12-C |
| FR-13 | Must | SN-02, SN-04 | SC-07, SC-08, SC-12 | MGMT | A, T-S | TC-FR-13-S, AN-FR-13 |
| FR-14 | Must | SN-04 | SC-08, SC-12 | MGMT | T-S | TC-FR-14-S |
| FR-15 | Must | SN-04 | SC-05, SC-12 | MGMT | T-U | TC-FR-15-U |
| FR-16 | Should | SN-05 | SC-06 | MGMT | T-U | TC-FR-16-U |
| FR-17 | Should | SN-07 | SC-06, SC-07 | MGMT | T-U | TC-FR-17-U |
| FR-18 | Should | SN-02, SN-04 | SC-13 | MGMT, CTRL | T-U, T-S | TC-FR-18-U, TC-FR-18-S |
| FR-19 | Must | SN-02, SN-04 | SC-08, SC-11, SC-12, SC-14 | CTRL, SUP | T-S | TC-FR-19-S |
| FR-20 | Must | SN-01 | SC-02 | CTRL | T-S | TC-FR-20-S |
| FR-21 | Must | SN-01, SN-02 | SC-03 | CTRL | T-U, I | TC-FR-21-U, IN-FR-21 |
| FR-22 | Should | SN-02 | SC-02, SC-03 | CTRL | T-U | TC-FR-22-U |
| FR-23 | Must | SN-05 | SC-02, SC-09 | SUP | T-U | TC-FR-23-U |
| FR-24 | Must | SN-07 | SC-02 | CTRL | T-U | TC-FR-24-U |
| FR-25 | Should | SN-02, SN-04 | SC-10 | CTRL, SUP | T-S | TC-FR-25-S |
| FR-26 | Could | SN-04 | SC-17 | MGMT | A, T-S | TC-FR-26-S, AN-FR-26 |
| FR-27 | Could | SN-01 | SC-18 | MGMT | T-S | TC-FR-27-S |
| PR-01 | Must | SN-01 | SC-02 | CTRL | T-S | TC-PR-01-S |
| PR-02 | Must | SN-02 | SC-04 | CTRL | T-S | TC-PR-02-S |
| PR-03 | Should | SN-01, SN-03 | SC-01, SC-04, SC-05 | CTRL | T-S | TC-PR-03-S |
| PR-04 | Must | SN-04 | SC-08, SC-12 | MGMT | T-S | TC-PR-04-S |
| PR-05 | Must | SN-02 | SC-08, SC-11, SC-14 | CTRL | T-S | TC-PR-05-S |
| PR-06 | Must | SN-02 | SC-09 | CTRL | T-S | TC-PR-06-S |
| PR-07 | Should | SN-08 | — | RT/SIM | T, A | AN-PR-07 |
| SR-01 | Must | SN-02 | SC-03, SC-04, SC-09, SC-10 | CTRL, SUP | A, T-S | TC-SR-01-S, AN-SR-01 |
| SR-02 | Must | SN-02 | SC-04, SC-15 | SUP | T-U, T-S | TC-SR-02-U, TC-SR-02-S |
| SR-03 | Must | SN-02 | SC-03, SC-09 | COMM, CTRL | T-S | TC-SR-03-S |
| SR-04 | Must | SN-02, SN-05 | SC-09 | SUP | T-U, T-S | TC-SR-04-U, TC-SR-04-S |
| SR-05 | Must | SN-04 | SC-08, SC-11, SC-12, SC-16 | MGMT, SUP | A, T-S | TC-SR-05-S, AN-SR-05 |
| SR-06 | Must | SN-01, SN-02 | SC-03 | CTRL | A, T-S | TC-SR-06-S, AN-SR-06 |
| SR-07 | Should | SN-02, SN-05 | SC-14 | SUP | T-S | TC-SR-07-S |
| SR-08 | Should | SN-05 | SC-05 | SUP | T-S | TC-SR-08-S |
| SR-09 | Must | SN-02 | SC-03, SC-04, SC-10 | SUP | T-U, T-S | TC-SR-09-U, TC-SR-09-S |
| SR-10 | Should | SN-02, SN-08 | — | SUP | T-C | TC-SR-10-C |
| SR-11 | Should | SN-02 | SC-16 | SUP | T-S | TC-SR-11-S |
| CR-01 | Must | SN-01, SN-02 | SC-02 | COMM | T-U, T-C | TC-CR-01-U, TC-CR-01-C |
| CR-02 | Must | SN-03, SN-04 | — | COMM | T-C | TC-CR-02-C |
| CR-03 | Must | SN-02 | SC-04 | COMM | T-U | TC-CR-03-U |
| CR-04 | Must | SN-04 | — | MGMT | I, T-U | TC-CR-04-U, IN-CR-04 |
| CR-05 | Must | SN-02 | — | MGMT | A | AN-CR-05 |
| CR-06 | Must | SN-02 | SC-03, SC-09 | COMM | T-C, T-S | TC-CR-06-C, TC-CR-06-S |
| CR-07 | Must | SN-08, SN-02 | — | RT/SIM | A, I | AN-CR-07, IN-CR-07 |
| CR-08 | Must | SN-08 | — | RT/SIM | A, T-S | TC-CR-08-S, AN-CR-08 |
| CR-09 | Should | SN-06, SN-08 | — | COMM | T-C | TC-CR-09-C |
| CR-10 | Could | SN-02 | SC-19 | COMM | T-C | TC-CR-10-C |
| SE-01 | Should | SN-06 | SC-15 | COMM | T-U | TC-SE-01-U |
| SE-02 | Must | SN-06 | SC-15 | COMM | T-U | TC-SE-02-U |
| SE-03 | Should | SN-02, SN-06 | SC-15 | SUP | T-U | TC-SE-03-U |
| SE-04 | Should | SN-07 | — | COMM, MGMT | I | IN-SE-04 |
| SE-05 | Should | SN-06 | SC-15 | COMM | T-U | TC-SE-05-U |

### 10.1 Coverage

| Need | # reqs |
|---|---|
| SN-01 | 7 |
| SN-02 | 28 |
| SN-03 | 8 |
| SN-04 | 16 |
| SN-05 | 6 |
| SN-06 | 6 |
| SN-07 | 3 |
| SN-08 | 5 |

| Scenario | Requirements |
|---|---|
| SC-01 | FR-01, FR-02, FR-03, FR-04, FR-07, PR-03 |
| SC-02 | FR-20, FR-22, FR-23, FR-24, PR-01, CR-01 |
| SC-03 | FR-21, FR-22, SR-01, SR-03, SR-06, SR-09, CR-06 |
| SC-04 | PR-02, PR-03, SR-01, SR-02, SR-09, CR-03 |
| SC-05 | FR-06, FR-07, FR-15, PR-03, SR-08 |
| SC-06 | FR-10, FR-11, FR-16, FR-17 |
| SC-07 | FR-12, FR-13, FR-17 |
| SC-08 | FR-13, FR-14, FR-19, PR-04, PR-05, SR-05 |
| SC-09 | FR-23, PR-06, SR-01, SR-03, SR-04, CR-06 |
| SC-10 | FR-09, FR-25, SR-01, SR-09 |
| SC-11 | FR-08, FR-09, FR-19, PR-05, SR-05 |
| SC-12 | FR-13, FR-14, FR-15, FR-19, PR-04, SR-05 |
| SC-13 | FR-18 |
| SC-14 | FR-19, PR-05, SR-07 |
| SC-15 | FR-02, SR-02, SE-01, SE-02, SE-03, SE-05 |
| SC-16 | FR-05, SR-05, SR-11 |
| SC-17 | FR-26 |
| SC-18 | FR-27 |
| SC-19 | CR-10 |

| Component | # reqs allocated |
|---|---|
| COMM | 11 |
| MGMT | 25 |
| CTRL | 16 |
| SUP | 13 |
| RT/SIM | 3 |

## 11. Test plan seeds for ESE Task 4

ESE Task 4 asks for 5 unit (validation) tests traced to requirements, at least 5 defect tests, 3 component/interface tests and one block developed test-first. Proposed selection from the matrix above:

| ESE item | Test | Requirement | What it shows |
|---|---|---|---|
| Unit (validation) 1 | TC-FR-11-U | FR-11 | Deputy reselection triggers and the 10 % hysteresis. |
| Unit (validation) 2 | TC-FR-03-U | FR-03 | Join rejected for ineligible, unhealthy, or full platoon. |
| Unit (validation) 3 | TC-CR-03-U | CR-03 | Predecessor loss flagged after 150 ms. |
| Unit (validation) 4 | TC-SR-09-U | SR-09 | Radar emergency brake at the TTC and distance thresholds. |
| Unit (validation) 5 | TC-FR-24-U | FR-24 | Set speed limited to v_max. |
| Defect 1 | TC-SE-01-U | SE-01 | Tampered or wrongly keyed message is discarded. |
| Defect 2 | TC-SE-02-U | SE-02 | Replayed or outdated message is discarded. |
| Defect 3 | TC-FR-02-C | FR-02 | Unsolicited or forged `JOIN_ACCEPT` is ignored. |
| Defect 4 | TC-SE-03-U | SE-03 | Implausible V2V data marked invalid. |
| Defect 5 | TC-CR-04-U | CR-04 | Every waiting state leaves on timeout when a message is lost. |
| Defect 6 | TC-FR-15-U | FR-15 | Leader may not leave a driverless member without successor. |
| Component / interface 1 | TC-CR-02-C | CR-02 | COMM ↔ MGMT: ACK, retry and failure report. |
| Component / interface 2 | TC-FR-07-C | FR-07 | MGMT across trucks: identical membership lists. |
| Component / interface 3 | TC-CR-06-C | CR-06 | COMM → CTRL: emergency message to brake command within 100 ms. |
| Test-first block | Message validator (COMM) | SE-01, SE-02, SE-03, CR-03 | A pure function with crisp pass criteria: ideal for TDD with a CUnit/GoogleTest-style framework. |

## 12. SysML requirement diagrams

### 12.1 Overview diagram

![SysML requirement diagram, overview: containment, deriveReqt, refine](req-overview.png)

### 12.2 Traceability diagram

![SysML requirement diagram, traceability: satisfy, refine, verify](req-traceability.png)
