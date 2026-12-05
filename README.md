# ESE-DPS-Project-Work

# Truck Platooning System

## Project Overview

This project explores a truck platooning system in which a leading truck coordinates with multiple follower trucks through Vehicle-to-Vehicle (V2V) communication.

The project combines model-based systems engineering, distributed communication, vehicle control, concurrent programming, and system verification.

## Project Objectives

- Identify data, signals and events exchanged between trucks.
- Define a suitable communication protocol.
- Model communication and control behaviour using UML/SysML.
- Develop a functional truck platooning simulation.
- Refine the simulation using Pthreads and OpenMP.
- Evaluate correctness, robustness, synchronization and performance.


## Current Development Status

| Task | Status |
|---|---|
| GitHub repository structure and README | Completed |
| Three use cases (UC-01, UC-02, UC-03) | Initial analysis completed |
| Data, signals and events | Initial analysis completed |
| V2V communication protocol | Initial specification completed |
| Communication message types | Defined for all three use cases |
| System requirements (REQ-01 to REQ-10) | Initial specification completed |
| Requirements-to-use-case traceability | Defined |
| System requirements diagram | Initial diagram prepared |
| UML state machine diagrams | Prepared for all three use cases |
| Control behaviour and distance management | Initial specification prepared; refinement pending |
| Activity diagrams | Planned |
| Sequence diagrams | Planned |
| SysML architecture (BDD/IBD) | Planned |
| Sequential C++ implementation | Starter code prepared; implementation pending |
| Pthreads / OpenMP implementation | Planned |
| Verification, testing and performance evaluation | Planned |
 

## Architecture

The proposed system contains one leader truck and multiple follower trucks.

Each follower monitors its distance to the preceding vehicle, processes communication messages, and adjusts its control behaviour.

The simulation will initially use a sequential model, followed by concurrent and parallel implementations.

## Development Workflow

Project activities are managed using GitHub Issues, branches, commits and pull requests.

The development process follows iterative refinement:

Requirements → Modeling → Functional Implementation → Concurrent Implementation → Verification

1. Review and refine the system requirements, use cases, and state machine diagrams.
2. Develop activity and sequence diagrams for the three use cases.
3. Define the ESE SysML analysis and design architecture (BDD/IBD).
4. Refine distance control, communication failure handling, and system stability.
5. Implement and test the sequential C++ truck platooning simulation.
6. Refine the functional implementation using Pthreads and OpenMP.
7. Perform functional verification, synchronization testing, and performance evaluation.