# Truck Platooning: Architecture (Step 2)

## 1. Approach
The platooning function is a **feature inside an existing truck**, not a vehicle on its own. So the architecture starts at the truck: what we **reuse** (radar, camera, speed/accel sensors, GNSS, longitudinal controller, safety supervisor, HMI, CAN/J1939) and what we **add** (V2V radio + antennas, our own Platooning Control Unit, secure key store, HMI screens).

Key decisions: the V2V radio belongs to our system; we send **acceleration requests** to the truck's longitudinal controller (no raw throttle/brake); the truck's safety supervisor and the driver's brake pedal always override us; our software never steers.

## 2. Truck context

![truck-context.png](truck-context.png)

## 3. Block definition diagrams


## 4. Internal block diagram


## 5. Behaviour: state machines (DPS Task 1, ESE Task 2)

**Membership manager**


**Leadership manager (role)**


**Mode supervisor (control mode)**


## 6. V2V protocol

**Joining a platoon**


**Emergency brake**