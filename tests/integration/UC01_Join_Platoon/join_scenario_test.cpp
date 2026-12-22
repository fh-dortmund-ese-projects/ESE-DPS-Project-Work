#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>

#include "use_cases/join_platoon/join_simulation.hpp"

namespace {

void require(bool condition, const std::string& message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

platoon::JoinScenarioConfig safeScenario() {
  platoon::JoinScenarioConfig config;
  config.platoonId = "P1";
  config.initialMembers = {
      {"T0", platoon::TruckRole::Leader, {200.0, 18.0, 20.0, 0.0, false}},
      {"T2", platoon::TruckRole::Follower, {150.0, 18.0, 20.0, 0.0, false}},
  };
  config.candidate = {
      "T1", platoon::TruckRole::Follower, {100.0, 18.0, 20.0, 0.0, false}};
  config.policy = {10.0, 1.0, 5, 300};
  return config;
}

void testAcceptedJoinUpdatesAllFollowers() {
  const auto result = platoon::runJoinScenario(safeScenario());
  require(result.accepted, "A safe join should be accepted.");
  require(result.candidateState == platoon::JoinerState::Following,
          "The candidate should enter Following after membership update.");
  require(result.finalMemberIds == std::vector<std::string>{"T0", "T2", "T1"},
          "The candidate should be appended after the current tail.");
  require(result.membershipVersion == 2,
          "A successful join should increment the membership version.");
  require(std::find(result.informedMembers.begin(), result.informedMembers.end(),
                    "T2") != result.informedMembers.end(),
          "The existing follower should receive the join and membership events.");
  for (const auto& recipientView : result.recipientMemberships) {
    require(recipientView.second == result.finalMemberIds,
            "Every recipient should apply the same ordered membership.");
  }
  require(result.recipientMemberships.size() == 2,
          "The existing follower and candidate should receive membership.");
}

void testUnsafeGapDoesNotChangeMembership() {
  auto config = safeScenario();
  config.candidate.status.positionM = 120.0;
  const auto result = platoon::runJoinScenario(config);
  require(!result.accepted, "An unsafe gap must be rejected.");
  require(result.rejectionReason == "UNSAFE_GAP",
          "The rejection should identify the unsafe gap.");
  require(result.candidateState == platoon::JoinerState::Idle,
          "A rejected candidate should return to Idle.");
  require(result.finalMemberIds == std::vector<std::string>{"T0", "T2"},
          "A rejected join must not change membership.");
}

void testDuplicateAndCapacityAreRejected() {
  auto duplicate = safeScenario();
  duplicate.candidate.id = "T2";
  const auto duplicateResult = platoon::runJoinScenario(duplicate);
  require(duplicateResult.rejectionReason == "DUPLICATE_TRUCK_ID",
          "Duplicate truck IDs must be rejected.");

  auto full = safeScenario();
  full.policy.maximumMembers = full.initialMembers.size();
  const auto fullResult = platoon::runJoinScenario(full);
  require(fullResult.rejectionReason == "PLATOON_FULL",
          "A full platoon must reject a new member.");

  auto unsupported = safeScenario();
  unsupported.requestedPosition = "MIDDLE";
  const auto unsupportedResult = platoon::runJoinScenario(unsupported);
  require(unsupportedResult.rejectionReason == "UNSUPPORTED_POSITION",
          "Unsupported insertion positions must be rejected.");
}

}  // namespace

int main() {
  try {
    testAcceptedJoinUpdatesAllFollowers();
    testUnsafeGapDoesNotChangeMembership();
    testDuplicateAndCapacityAreRejected();
  } catch (const std::exception& error) {
    std::cerr << "Join scenario test failed: " << error.what() << '\n';
    return 1;
  }
  std::cout << "Join scenario tests passed.\n";
  return 0;
}
