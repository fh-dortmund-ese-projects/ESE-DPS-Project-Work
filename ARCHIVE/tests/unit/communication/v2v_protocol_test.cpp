#include <iostream>
#include <stdexcept>
#include <string>

#include "communication/v2v/v2v_protocol.hpp"

namespace {

void require(bool condition, const std::string& message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

void requireInvalid(const std::string& encoded) {
  try {
    (void)platoon::deserializeMessage(encoded);
  } catch (const std::invalid_argument&) {
    return;
  }
  throw std::runtime_error("Invalid protocol message was accepted.");
}

void testJsonRoundTrip() {
  const platoon::V2VMessage original{
      1,
      platoon::MessageType::JoinRequest,
      "T1",
      "T0",
      1,
      platoon::currentTimestampMs(),
      {{"requestId", "join-T1-1"}, {"desiredPosition", "TAIL"}},
  };
  const auto decoded =
      platoon::deserializeMessage(platoon::serializeMessage(original));
  require(decoded.messageType == original.messageType &&
              decoded.senderId == original.senderId &&
              decoded.receiverId == original.receiverId &&
              decoded.sequenceNumber == original.sequenceNumber &&
              decoded.payload == original.payload,
          "V2V JSON round trip should preserve the message.");
}

void testInvalidMessagesAreRejected() {
  requireInvalid("{");
  requireInvalid(
      R"({"protocolVersion":2,"messageType":"JOIN_REQUEST","senderId":"T1","receiverId":"T0","sequenceNumber":1,"timestampMs":1000,"payload":{}})");
  requireInvalid(
      R"({"protocolVersion":1,"messageType":"UNKNOWN","senderId":"T1","receiverId":"T0","sequenceNumber":1,"timestampMs":1000,"payload":{}})");
  requireInvalid(
      R"({"protocolVersion":1,"messageType":"JOIN_REQUEST","senderId":"","receiverId":"T0","sequenceNumber":1,"timestampMs":1000,"payload":{}})");
  requireInvalid(
      R"({"protocolVersion":1,"messageType":"JOIN_REQUEST","senderId":"T1","receiverId":"T0","sequenceNumber":0,"timestampMs":1000,"payload":{}})");
  requireInvalid(
      R"({"protocolVersion":1,"messageType":"JOIN_REQUEST","senderId":"T1","receiverId":"T0","sequenceNumber":1,"timestampMs":1000,"payload":[]})");
}

}  // namespace

int main() {
  try {
    testJsonRoundTrip();
    testInvalidMessagesAreRejected();
  } catch (const std::exception& error) {
    std::cerr << "V2V protocol test failed: " << error.what() << '\n';
    return 1;
  }
  std::cout << "V2V protocol tests passed.\n";
  return 0;
}
