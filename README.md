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

            Task | Status 
|
| Data, signals and events | Initial draft prepared |
| Communication protocol | Initial concept prepared |
| UML state machines | Initial code drafted |
| Control behaviour | Initial specification prepared |
| SysML architecture | Planned |
| Sequential C++ implementation | Planned |
| Pthreads / OpenMP | Planned |
| Verification and testing | Planned |



## Architecture

The proposed system contains one leader truck and multiple follower trucks.

Each follower monitors its distance to the preceding vehicle, processes communication messages, and adjusts its control behaviour.

The simulation will initially use a sequential model, followed by concurrent and parallel implementations.

## Development Workflow

Development follows the GitHub issue, branch, and pull request workflow in
[docs/agile-workflow.md](docs/agile-workflow.md). New work starts as a story or
bug issue with clear acceptance criteria; pull requests link back to an issue.
The Maven CI workflow builds and tests changes targeting `main`.

## Next Development Iteration

1. Finalize communication and control models.
2. Develop initial SysML architecture.
3. Implement a sequential truck platooning simulation.
4. Introduce Pthreads and OpenMP.
5. Define and execute verification scenarios.
