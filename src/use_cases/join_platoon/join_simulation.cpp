#include "use_cases/join_platoon/join_simulation.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "communication/transport/posix_udp/udp_socket.hpp"

namespace platoon {
namespace {

using Json = nlohmann::json;
constexpr auto kReceiveTimeout = std::chrono::milliseconds(1000);

struct FollowerPeer {
  std::string id;
  UdpSocket socket;
};

void validateStatus(const VehicleStatus& status, const std::string& truckId) {
  if (truckId.empty() || !std::isfinite(status.positionM) ||
      !std::isfinite(status.lengthM) || !std::isfinite(status.speedMps) ||
      !std::isfinite(status.accelerationMps2) || status.lengthM <= 0.0 ||
      status.speedMps < 0.0) {
    throw std::invalid_argument("Invalid vehicle status for truck " + truckId);
  }
}

void validateConfig(const JoinScenarioConfig& config) {
  if (config.platoonId.empty() || config.initialMembers.empty()) {
    throw std::invalid_argument("A platoon ID and leader are required.");
  }
  if (config.candidate.role != TruckRole::Follower) {
    throw std::invalid_argument("A joining candidate cannot be a leader.");
  }
  if (config.initialMembers.front().role != TruckRole::Leader) {
    throw std::invalid_argument("The first platoon member must be the leader.");
  }
  if (config.policy.maximumMembers == 0 ||
      !std::isfinite(config.policy.minimumGapM) ||
      !std::isfinite(config.policy.timeHeadwaySeconds) ||
      config.policy.minimumGapM < 0.0 ||
      config.policy.timeHeadwaySeconds < 0.0 ||
      config.policy.maximumMessageAgeMs <= 0 ||
      config.initialMembershipVersion == 0) {
    throw std::invalid_argument("Join policy or membership version is invalid.");
  }
  if (config.initialMembers.size() > config.policy.maximumMembers) {
    throw std::invalid_argument("Initial platoon exceeds configured capacity.");
  }
  if (config.initialMembershipVersion ==
      std::numeric_limits<std::uint64_t>::max()) {
    throw std::invalid_argument("Membership version cannot be incremented.");
  }

  std::unordered_set<std::string> memberIds;
  for (std::size_t index = 0; index < config.initialMembers.size(); ++index) {
    const auto& member = config.initialMembers[index];
    const auto expectedRole =
        index == 0 ? TruckRole::Leader : TruckRole::Follower;
    if (member.id.empty() || member.role != expectedRole ||
        !memberIds.insert(member.id).second) {
      throw std::invalid_argument("Initial platoon membership is invalid.");
    }
    validateStatus(member.status, member.id);
  }
  validateStatus(config.candidate.status, config.candidate.id);
}

Json statusToJson(const VehicleStatus& status) {
  return Json{
      {"positionM", status.positionM},
      {"lengthM", status.lengthM},
      {"speedMps", status.speedMps},
      {"accelerationMps2", status.accelerationMps2},
      {"braking", status.braking},
  };
}

VehicleStatus statusFromJson(const Json& json) {
  if (!json.is_object()) {
    throw std::invalid_argument("Vehicle status must be a JSON object.");
  }
  VehicleStatus status;
  try {
    status.positionM = json.at("positionM").get<double>();
    status.lengthM = json.at("lengthM").get<double>();
    status.speedMps = json.at("speedMps").get<double>();
    status.accelerationMps2 = json.at("accelerationMps2").get<double>();
    status.braking = json.at("braking").get<bool>();
  } catch (const nlohmann::json::exception& error) {
    throw std::invalid_argument(std::string("Invalid vehicle status: ") +
                                error.what());
  }
  validateStatus(status, "message");
  return status;
}

double bumperGapM(const VehicleStatus& predecessor,
                  const VehicleStatus& follower) {
  return predecessor.positionM - predecessor.lengthM - follower.positionM;
}

double requiredGapM(const VehicleStatus& follower, const JoinPolicy& policy) {
  return std::max(policy.minimumGapM,
                  follower.speedMps * policy.timeHeadwaySeconds);
}

V2VMessage makeMessage(MessageType type, const std::string& sender,
                       const std::string& receiver, std::uint64_t sequence,
                       Json payload) {
  return V2VMessage{1, type, sender, receiver, sequence, currentTimestampMs(),
                    std::move(payload)};
}

V2VMessage receiveExpected(const UdpSocket& socket,
                           const sockaddr_in& expectedSource,
                           const std::string& expectedSender,
                           const std::string& expectedReceiver,
                           MessageType expectedType,
                           std::uint64_t expectedSequence,
                           std::int64_t maximumAgeMs) {
  const auto datagram = socket.receiveFrom(kReceiveTimeout);
  if (!sameEndpoint(datagram.sender, expectedSource)) {
    throw std::invalid_argument("V2V datagram came from an unexpected endpoint.");
  }

  const auto message = deserializeMessage(datagram.payload);
  if (message.senderId != expectedSender ||
      message.receiverId != expectedReceiver ||
      message.messageType != expectedType ||
      message.sequenceNumber != expectedSequence ||
      !isFresh(message, std::chrono::milliseconds(maximumAgeMs))) {
    throw std::invalid_argument("V2V message failed header or freshness checks.");
  }
  return message;
}

Json membershipPayload(const std::vector<Truck>& members,
                       const std::string& requestId,
                       std::uint64_t membershipVersion) {
  Json entries = Json::array();
  for (std::size_t index = 0; index < members.size(); ++index) {
    entries.push_back({
        {"truckId", members[index].id},
        {"role", index == 0 ? "LEADER" : "FOLLOWER"},
        {"predecessorId", index == 0 ? "" : members[index - 1].id},
    });
  }
  return Json{
      {"requestId", requestId},
      {"membershipVersion", membershipVersion},
      {"members", std::move(entries)},
  };
}

void validateMembershipUpdate(const Json& payload, const std::string& requestId,
                              std::uint64_t membershipVersion,
                              const std::vector<Truck>& expectedMembers) {
  if (payload.value("requestId", std::string{}) != requestId ||
      payload.value("membershipVersion", std::uint64_t{0}) !=
          membershipVersion ||
      !payload.contains("members") || !payload.at("members").is_array() ||
      payload.at("members").size() != expectedMembers.size()) {
    throw std::invalid_argument("Membership update header or member list is invalid.");
  }

  const auto& entries = payload.at("members");
  for (std::size_t index = 0; index < expectedMembers.size(); ++index) {
    const std::string expectedRole = index == 0 ? "LEADER" : "FOLLOWER";
    const std::string expectedPredecessor =
        index == 0 ? "" : expectedMembers[index - 1].id;
    if (entries[index].value("truckId", std::string{}) !=
            expectedMembers[index].id ||
        entries[index].value("role", std::string{}) != expectedRole ||
        entries[index].value("predecessorId", std::string{}) !=
            expectedPredecessor) {
      throw std::invalid_argument(
          "Membership update contains an inconsistent truck order.");
    }
  }
}

std::vector<std::string> memberIds(const std::vector<Truck>& members) {
  std::vector<std::string> ids;
  ids.reserve(members.size());
  for (const auto& member : members) {
    ids.push_back(member.id);
  }
  return ids;
}

}  // namespace

std::string_view joinerStateName(JoinerState state) {
  switch (state) {
    case JoinerState::Idle:
      return "Idle";
    case JoinerState::Joining:
      return "Joining";
    case JoinerState::Following:
      return "Following";
    case JoinerState::SafeMode:
      return "SafeMode";
  }
  throw std::invalid_argument("Unknown joiner state.");
}

JoinSimulationResult runJoinScenario(const JoinScenarioConfig& config) {
  validateConfig(config);

  JoinSimulationResult result;
  result.membershipVersion = config.initialMembershipVersion;
  result.finalMemberIds = memberIds(config.initialMembers);

  UdpSocket leaderSocket;
  UdpSocket candidateSocket;
  std::vector<std::unique_ptr<FollowerPeer>> followerPeers;
  followerPeers.reserve(config.initialMembers.size() - 1);
  for (std::size_t index = 1; index < config.initialMembers.size(); ++index) {
    followerPeers.push_back(std::make_unique<FollowerPeer>(
        FollowerPeer{config.initialMembers[index].id, UdpSocket{}}));
  }

  const auto& leader = config.initialMembers.front();
  const std::string requestId = "join-" + config.candidate.id + "-1";
  result.candidateState = JoinerState::Joining;
  result.eventLog.push_back(config.candidate.id +
                             " entered Joining and sent JOIN_REQUEST to " +
                             leader.id + ".");

  const auto& tail = config.initialMembers.back();
  const double gapM = bumperGapM(tail.status, config.candidate.status);
  const double neededGapM = requiredGapM(config.candidate.status, config.policy);
  result.gapM = gapM;
  result.requiredGapM = neededGapM;

  const auto request = makeMessage(
      MessageType::JoinRequest, config.candidate.id, leader.id, 1,
      Json{
          {"requestId", requestId},
          {"platoonId", config.platoonId},
          {"truckId", config.candidate.id},
          {"desiredPosition", config.requestedPosition},
          {"currentStatus", statusToJson(config.candidate.status)},
      });
  candidateSocket.sendTo(leaderSocket.endpoint(), serializeMessage(request));

  const auto receivedRequest =
      receiveExpected(leaderSocket, candidateSocket.endpoint(),
                      config.candidate.id, leader.id, MessageType::JoinRequest,
                      1, config.policy.maximumMessageAgeMs);
  const auto& requestPayload = receivedRequest.payload;
  if (requestPayload.value("requestId", std::string{}) != requestId ||
      requestPayload.value("platoonId", std::string{}) != config.platoonId ||
      requestPayload.value("truckId", std::string{}) != config.candidate.id ||
  requestPayload.value("desiredPosition", std::string{}) !=
      config.requestedPosition ||
      statusFromJson(requestPayload.at("currentStatus")).positionM !=
          config.candidate.status.positionM) {
    throw std::invalid_argument("JOIN_REQUEST payload does not match sender.");
  }

  std::string rejectionReason;
  const auto duplicate = std::find_if(
      config.initialMembers.begin(), config.initialMembers.end(),
      [&config](const Truck& member) { return member.id == config.candidate.id; });
  if (duplicate != config.initialMembers.end()) {
    rejectionReason = "DUPLICATE_TRUCK_ID";
  } else if (config.requestedPosition != "TAIL") {
    rejectionReason = "UNSUPPORTED_POSITION";
  } else if (config.initialMembers.size() >= config.policy.maximumMembers) {
    rejectionReason = "PLATOON_FULL";
  } else if (gapM < neededGapM) {
    rejectionReason = "UNSAFE_GAP";
  }

  std::unordered_map<std::string, std::uint64_t> leaderSequences;
  const auto nextLeaderSequence = [&leaderSequences](const std::string& receiver) {
    return ++leaderSequences[receiver];
  };

  const bool accepted = rejectionReason.empty();
  const auto response = makeMessage(
      MessageType::JoinResponse, leader.id, config.candidate.id,
      nextLeaderSequence(config.candidate.id),
      Json{
          {"requestId", requestId},
          {"status", accepted ? "ACCEPTED" : "REJECTED"},
          {"reason", rejectionReason},
          {"assignedPredecessorId", accepted ? tail.id : ""},
          {"predecessorStatus", statusToJson(tail.status)},
          {"gapM", gapM},
          {"requiredGapM", neededGapM},
      });
  leaderSocket.sendTo(candidateSocket.endpoint(), serializeMessage(response));

  const auto receivedResponse =
      receiveExpected(candidateSocket, leaderSocket.endpoint(), leader.id,
                      config.candidate.id, MessageType::JoinResponse, 1,
                      config.policy.maximumMessageAgeMs);
  if (receivedResponse.payload.value("requestId", std::string{}) != requestId) {
    throw std::invalid_argument("JOIN_RESPONSE does not match the request.");
  }

  const auto responseStatus =
      receivedResponse.payload.value("status", std::string{});
  if (responseStatus != "ACCEPTED" && responseStatus != "REJECTED") {
    throw std::invalid_argument("JOIN_RESPONSE has an unsupported status.");
  }
  if (responseStatus == "REJECTED") {
    result.candidateState = JoinerState::Idle;
    result.rejectionReason =
        receivedResponse.payload.value("reason", std::string{"REJECTED"});
    result.eventLog.push_back(leader.id + " sent JOIN_RESPONSE REJECTED.");
    result.eventLog.push_back(config.candidate.id + " returned to Idle: " +
                              result.rejectionReason + ".");
    return result;
  }

  result.eventLog.push_back(leader.id + " sent JOIN_RESPONSE ACCEPTED.");

  const auto predecessorStatus =
      statusFromJson(receivedResponse.payload.at("predecessorStatus"));
  if (receivedResponse.payload.value("assignedPredecessorId", std::string{}) !=
      tail.id) {
    throw std::invalid_argument("JOIN_RESPONSE assigned an unexpected predecessor.");
  }
  const double candidateGap =
      bumperGapM(predecessorStatus, config.candidate.status);
  const double candidateRequiredGap =
      receivedResponse.payload.at("requiredGapM").get<double>();
  if (candidateGap < candidateRequiredGap ||
      std::abs(candidateGap - receivedResponse.payload.at("gapM").get<double>()) >
          1e-9) {
    result.candidateState = JoinerState::SafeMode;
    result.rejectionReason = "SAFE_GAP_VERIFICATION_FAILED";
    result.eventLog.push_back(
        config.candidate.id +
        " entered SafeMode because its local gap check disagreed.");
    return result;
  }

  result.eventLog.push_back(config.candidate.id + " verified the safe gap.");
  for (const auto& peer : followerPeers) {
    const auto pendingMessage = makeMessage(
        MessageType::JoinPending, leader.id, peer->id,
        nextLeaderSequence(peer->id),
        Json{
            {"requestId", requestId},
            {"candidateId", config.candidate.id},
            {"assignedPredecessorId", tail.id},
            {"targetPosition", "TAIL"},
        });
    leaderSocket.sendTo(peer->socket.endpoint(),
                        serializeMessage(pendingMessage));
    const auto receivedPending = receiveExpected(
        peer->socket, leaderSocket.endpoint(), leader.id, peer->id,
        MessageType::JoinPending, 1, config.policy.maximumMessageAgeMs);
    if (receivedPending.payload.value("requestId", std::string{}) != requestId ||
        receivedPending.payload.value("candidateId", std::string{}) !=
            config.candidate.id ||
        receivedPending.payload.value("assignedPredecessorId", std::string{}) !=
            tail.id) {
      throw std::invalid_argument("JOIN_PENDING payload is invalid.");
    }
    result.informedMembers.push_back(peer->id);
    result.eventLog.push_back(leader.id + " sent JOIN_PENDING to " +
                              peer->id + ".");
  }

  result.eventLog.push_back(config.candidate.id + " sent JOIN_COMPLETED.");
  const auto completed = makeMessage(
      MessageType::JoinCompleted, config.candidate.id, leader.id, 2,
      Json{
          {"requestId", requestId},
          {"platoonId", config.platoonId},
          {"safeGapConfirmed", true},
          {"gapM", candidateGap},
      });
  candidateSocket.sendTo(leaderSocket.endpoint(), serializeMessage(completed));
  const auto receivedCompleted =
      receiveExpected(leaderSocket, candidateSocket.endpoint(),
                      config.candidate.id, leader.id,
                      MessageType::JoinCompleted, 2,
                      config.policy.maximumMessageAgeMs);
  if (receivedCompleted.payload.value("requestId", std::string{}) != requestId ||
      receivedCompleted.payload.value("platoonId", std::string{}) !=
          config.platoonId ||
      !receivedCompleted.payload.value("safeGapConfirmed", false)) {
    throw std::invalid_argument("JOIN_COMPLETED payload is invalid.");
  }
  const double confirmedGapM =
      receivedCompleted.payload.value("gapM", -1.0);
  if (!std::isfinite(confirmedGapM) ||
      std::abs(confirmedGapM - gapM) > 1e-9 || confirmedGapM < neededGapM) {
    throw std::invalid_argument("JOIN_COMPLETED safe-gap value is invalid.");
  }

  auto updatedMembers = config.initialMembers;
  updatedMembers.push_back(config.candidate);
  const auto updatedVersion = config.initialMembershipVersion + 1;
  const auto updatePayload =
      membershipPayload(updatedMembers, requestId, updatedVersion);

  for (const auto& peer : followerPeers) {
    const auto update = makeMessage(
        MessageType::MembershipUpdate, leader.id, peer->id,
        nextLeaderSequence(peer->id), updatePayload);
    leaderSocket.sendTo(peer->socket.endpoint(), serializeMessage(update));
    const auto receivedUpdate = receiveExpected(
        peer->socket, leaderSocket.endpoint(), leader.id, peer->id,
        MessageType::MembershipUpdate, 2, config.policy.maximumMessageAgeMs);
    validateMembershipUpdate(receivedUpdate.payload, requestId, updatedVersion,
                             updatedMembers);
    result.recipientMemberships.emplace_back(peer->id, memberIds(updatedMembers));
    result.eventLog.push_back(leader.id + " sent MEMBERSHIP_UPDATE to " +
                              peer->id + ".");
  }

  const auto candidateUpdate = makeMessage(
      MessageType::MembershipUpdate, leader.id, config.candidate.id,
      nextLeaderSequence(config.candidate.id), updatePayload);
  leaderSocket.sendTo(candidateSocket.endpoint(),
                      serializeMessage(candidateUpdate));
  const auto receivedCandidateUpdate =
      receiveExpected(candidateSocket, leaderSocket.endpoint(), leader.id,
                      config.candidate.id, MessageType::MembershipUpdate, 2,
                      config.policy.maximumMessageAgeMs);
  validateMembershipUpdate(receivedCandidateUpdate.payload, requestId,
                           updatedVersion, updatedMembers);

  result.informedMembers.push_back(config.candidate.id);
  result.recipientMemberships.emplace_back(config.candidate.id,
                                            memberIds(updatedMembers));
  result.finalMemberIds = memberIds(updatedMembers);
  result.membershipVersion = updatedVersion;
  result.accepted = true;
  result.candidateState = JoinerState::Following;
  result.eventLog.push_back("Membership committed as version " +
                            std::to_string(updatedVersion) + ".");
  result.eventLog.push_back(leader.id + " sent MEMBERSHIP_UPDATE to " +
                            config.candidate.id + ".");
  result.eventLog.push_back(config.candidate.id + " entered Following.");
  return result;
}

}  // namespace platoon
