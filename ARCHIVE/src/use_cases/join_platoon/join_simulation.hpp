#pragma once

#include <cstddef>
#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "communication/v2v/v2v_protocol.hpp"
#include "domain/vehicle.hpp"

namespace platoon {

struct JoinPolicy {
  double minimumGapM{0.0};
  double timeHeadwaySeconds{0.0};
  std::size_t maximumMembers{0};
  std::int64_t maximumMessageAgeMs{300};
};

struct JoinScenarioConfig {
  std::string platoonId;
  std::vector<Truck> initialMembers;
  Truck candidate;
  JoinPolicy policy;
  std::string requestedPosition{"TAIL"};
  std::uint64_t initialMembershipVersion{1};
};

enum class JoinerState { Idle, Joining, Following, SafeMode };

struct JoinSimulationResult {
  bool accepted{false};
  JoinerState candidateState{JoinerState::Idle};
  std::string rejectionReason;
  double gapM{0.0};
  double requiredGapM{0.0};
  std::uint64_t membershipVersion{1};
  std::vector<std::string> finalMemberIds;
  std::vector<std::string> informedMembers;
  std::vector<std::pair<std::string, std::vector<std::string>>>
      recipientMemberships;
  std::vector<std::string> eventLog;
};

JoinSimulationResult runJoinScenario(const JoinScenarioConfig& config);
std::string_view joinerStateName(JoinerState state);

}  // namespace platoon
