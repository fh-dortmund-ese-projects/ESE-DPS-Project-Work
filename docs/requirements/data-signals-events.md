
1. Proposed use cases


UC-01: Truck Joining and Leaving	
Objective: Coordinate safe entry into or exit from the platoon	
Main events: Join, leave, communication failure

UC-02: Maintaining Following Distance
Objective: Adjust follower speed and braking to maintain the required gap	
Main events: Emergency braking, communication failure

UC-03: Emergency and Failure Handling
Objective: Respond to sudden braking or communication loss
Main events: Emergency braking, communication failure


Use Case: UC-01
Data	: Truck ID, speed, position, distance
Signals: Acceleration, braking, heartbeat
Events: Join, leave, communication failure

Use Case: UC-02
Data	: Speed, distance, position, truck ID
Signals: Acceleration, braking, heartbeat, steering (if applicable)
Events: Emergency braking, communication failure

Use Case: UC-03
Data	: Truck ID, speed, distance, optional position
Signals: Braking, heartbeat, acceleration
Events: Emergency braking, communication failure







