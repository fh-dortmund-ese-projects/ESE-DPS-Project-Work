#include "communication/v2v/v2v_protocol.hpp"

#include <stdexcept>

namespace platoon {
namespace {

template <typename T>
T requiredValue(const nlohmann::json& object, const char* key) {
  if (!object.contains(key)) {
    throw std::invalid_argument(std::string("Missing message field: ") + key);
  }

  try {
    return object.at(key).get<T>();
  } catch (const nlohmann::json::exception& error) {
    throw std::invalid_argument(std::string("Invalid message field ") + key +
                                ": " + error.what());
  }
}

}  // namespace

std::string_view messageTypeName(MessageType type) {
  switch (type) {
    case MessageType::JoinRequest:
      return "JOIN_REQUEST";
    case MessageType::JoinResponse:
      return "JOIN_RESPONSE";
    case MessageType::JoinPending:
      return "JOIN_PENDING";
    case MessageType::JoinCompleted:
      return "JOIN_COMPLETED";
    case MessageType::MembershipUpdate:
      return "MEMBERSHIP_UPDATE";
  }
  throw std::invalid_argument("Unknown V2V message type.");
}

MessageType parseMessageType(std::string_view name) {
  if (name == "JOIN_REQUEST") return MessageType::JoinRequest;
  if (name == "JOIN_RESPONSE") return MessageType::JoinResponse;
  if (name == "JOIN_PENDING") return MessageType::JoinPending;
  if (name == "JOIN_COMPLETED") return MessageType::JoinCompleted;
  if (name == "MEMBERSHIP_UPDATE") return MessageType::MembershipUpdate;
  throw std::invalid_argument("Unsupported V2V message type: " +
                              std::string(name));
}

std::string serializeMessage(const V2VMessage& message) {
  if (message.protocolVersion != 1 || message.senderId.empty() ||
      message.receiverId.empty() || message.sequenceNumber == 0 ||
      message.timestampMs <= 0 || !message.payload.is_object()) {
    throw std::invalid_argument("V2V message header or payload is invalid.");
  }

  nlohmann::json encoded{
      {"protocolVersion", message.protocolVersion},
      {"messageType", messageTypeName(message.messageType)},
      {"senderId", message.senderId},
      {"receiverId", message.receiverId},
      {"sequenceNumber", message.sequenceNumber},
      {"timestampMs", message.timestampMs},
      {"payload", message.payload},
  };
  return encoded.dump();
}

V2VMessage deserializeMessage(std::string_view jsonText) {
  nlohmann::json encoded;
  try {
    encoded = nlohmann::json::parse(jsonText);
  } catch (const nlohmann::json::parse_error& error) {
    throw std::invalid_argument(std::string("Malformed V2V JSON: ") +
                                error.what());
  }

  if (!encoded.is_object()) {
    throw std::invalid_argument("V2V message must be a JSON object.");
  }

  V2VMessage message;
  message.protocolVersion = requiredValue<int>(encoded, "protocolVersion");
  if (message.protocolVersion != 1) {
    throw std::invalid_argument("Unsupported V2V protocol version.");
  }

  message.messageType =
      parseMessageType(requiredValue<std::string>(encoded, "messageType"));
  message.senderId = requiredValue<std::string>(encoded, "senderId");
  message.receiverId = requiredValue<std::string>(encoded, "receiverId");
  message.sequenceNumber =
      requiredValue<std::uint64_t>(encoded, "sequenceNumber");
  message.timestampMs = requiredValue<std::int64_t>(encoded, "timestampMs");

  if (!encoded.contains("payload") || !encoded.at("payload").is_object()) {
    throw std::invalid_argument("V2V payload must be a JSON object.");
  }
  message.payload = encoded.at("payload");

  if (message.senderId.empty() || message.receiverId.empty() ||
      message.sequenceNumber == 0 || message.timestampMs <= 0) {
    throw std::invalid_argument("V2V message header contains invalid values.");
  }
  return message;
}

std::int64_t currentTimestampMs() {
  const auto now = std::chrono::system_clock::now().time_since_epoch();
  return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}

bool isFresh(const V2VMessage& message, std::chrono::milliseconds maximumAge) {
  const auto now = currentTimestampMs();
  const auto age = now - message.timestampMs;
  return age >= 0 && age <= maximumAge.count();
}

}  // namespace platoon
