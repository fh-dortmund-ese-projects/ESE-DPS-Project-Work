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
| Project structure and use-case analysis | Initial analysis completed |
| Requirements, V2V protocol, and UML/SysML models | Initial specifications prepared |
| UC-01 join message and data definitions | Initial specification implemented |
| Sequential C++ join simulation | Localhost UDP/JSON demo and scenario tests |
| Pthreads / OpenMP implementations | Planned |
| Leave, heartbeat, emergency, and timeout flows | Planned |
| FreeRTOS integration | Deferred |

## Architecture

The proposed system contains one leader truck and multiple follower trucks.

Each follower monitors its distance to the preceding vehicle, processes communication messages, and adjusts its control behaviour.

The join scenario starts with a sequential model, followed by concurrent and
parallel implementations. The current UDP demo binds only to localhost and is
for simulation/testing; it must not be connected to real vehicles.

Source code is organized by responsibility:

```text
src/
  domain/                         Truck and vehicle-state types
  communication/
    v2v/                          TPP message format and JSON codec
    transport/posix_udp/          Local POSIX UDP transport
  use_cases/join_platoon/         UC-01 join coordination
  execution/sequential/           Sequential demo entry point
```

Tests are separated into `tests/unit/` for protocol behavior and
`tests/integration/UC01_Join_Platoon/` for the join scenario. Leave, safe
following, communication-failure, Pthreads, and OpenMP modules will be added
under their corresponding use-case or execution directories when implemented.

## Development Workflow

Track stories and bugs in GitHub Issues, and link pull requests to their
acceptance criteria. The C++ GitHub Actions workflow builds and tests the
simulator.

## Build the join simulation (WSL/Linux)

Install the C++ and JSON development dependencies, then build and test:

```shell
sudo apt-get update
sudo apt-get install -y build-essential cmake nlohmann-json3-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
./build/join_simulation safe
```

Try `unsafe-gap`, `duplicate`, or `full` instead of `safe` to see join
rejections. See [docs/communication/protocol.md](docs/communication/protocol.md)
and [docs/requirements/data-signals-events.md](docs/requirements/data-signals-events.md)
for the implemented V2V message fields and join flow.

The development process follows iterative refinement:

Requirements → Modeling → Functional Implementation → Concurrent Implementation → Verification

1. Review and refine the system requirements, use cases, and state machine diagrams.
2. Develop activity and sequence diagrams for the three use cases.
3. Define the ESE SysML analysis and design architecture (BDD/IBD).
4. Refine distance control, communication failure handling, and system stability.
5. Extend and verify the sequential simulation for the remaining use cases.
6. Refine the functional implementation using Pthreads and OpenMP.
7. Perform functional verification, synchronization testing, and performance evaluation.