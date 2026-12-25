#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>

#include <nlohmann/json.hpp>

namespace platoon {

enum class MessageType {
  JoinRequest,
  JoinResponse,
  JoinPending,
  JoinCompleted,
  MembershipUpdate
};

struct V2VMessage {
  int protocolVersion{1};
  MessageType messageType{MessageType::JoinRequest};
  std::string senderId;
  std::string receiverId;
  std::uint64_t sequenceNumber{0};
  std::int64_t timestampMs{0};
  nlohmann::json payload{nlohmann::json::object()};
};

std::string_view messageTypeName(MessageType type);
MessageType parseMessageType(std::string_view name);
std::string serializeMessage(const V2VMessage& message);
V2VMessage deserializeMessage(std::string_view jsonText);
std::int64_t currentTimestampMs();
bool isFresh(const V2VMessage& message, std::chrono::milliseconds maximumAge);

}  // namespace platoon
