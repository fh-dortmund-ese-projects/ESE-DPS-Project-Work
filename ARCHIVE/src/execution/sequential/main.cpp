#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

#include "use_cases/join_platoon/join_simulation.hpp"

namespace {

platoon::JoinScenarioConfig makeScenario(const std::string& name) {
  platoon::JoinScenarioConfig config;
  config.platoonId = "P1";
  config.initialMembers = {
      {"T0", platoon::TruckRole::Leader, {200.0, 18.0, 20.0, 0.0, false}},
      {"T2", platoon::TruckRole::Follower, {150.0, 18.0, 20.0, 0.0, false}},
  };
  config.candidate = {
      "T1", platoon::TruckRole::Follower, {100.0, 18.0, 20.0, 0.0, false}};
  config.policy = {10.0, 1.0, 5, 300};

  if (name == "unsafe-gap") {
    config.candidate.status.positionM = 120.0;
  } else if (name == "duplicate") {
    config.candidate.id = "T2";
  } else if (name == "full") {
    config.policy.maximumMembers = config.initialMembers.size();
  } else if (name != "safe") {
    throw std::invalid_argument(
        "Scenario must be safe, unsafe-gap, duplicate, or full.");
  }
  return config;
}

}  // namespace

int main(int argc, char* argv[]) {
  if (argc > 2) {
    std::cerr << "Usage: join_simulation [safe|unsafe-gap|duplicate|full]\n";
    return 1;
  }

  try {
    const std::string scenario = argc == 2 ? argv[1] : "safe";
    const auto result = platoon::runJoinScenario(makeScenario(scenario));

    std::cout << "Localhost-only V2V join simulation\n";
    for (const auto& event : result.eventLog) {
      std::cout << "- " << event << '\n';
    }

    std::cout << "Gap: " << std::fixed << std::setprecision(1) << result.gapM
              << " m; required: " << result.requiredGapM << " m\n";
    std::cout << "Candidate state: "
              << platoon::joinerStateName(result.candidateState) << '\n';
    std::cout << "Membership v" << result.membershipVersion << ": ";
    for (std::size_t index = 0; index < result.finalMemberIds.size(); ++index) {
      if (index != 0) {
        std::cout << " -> ";
      }
      std::cout << result.finalMemberIds[index];
    }
    std::cout << '\n';
  } catch (const std::exception& error) {
    std::cerr << "Join simulation failed: " << error.what() << '\n';
    return 1;
  }

  return 0;
}