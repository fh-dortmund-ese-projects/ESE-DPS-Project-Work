#include "communication/transport/posix_udp/udp_socket.hpp"

#include <array>
#include <cerrno>
#include <climits>
#include <cstring>
#include <stdexcept>
#include <system_error>
#include <utility>

#include <arpa/inet.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

namespace platoon {

UdpSocket::UdpSocket() {
  descriptor_ = ::socket(AF_INET, SOCK_DGRAM, 0);
  if (descriptor_ < 0) {
    throw std::system_error(errno, std::generic_category(), "socket");
  }

  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  address.sin_port = htons(0);

  if (::bind(descriptor_, reinterpret_cast<const sockaddr*>(&address),
             sizeof(address)) < 0) {
    const int error = errno;
    ::close(descriptor_);
    descriptor_ = -1;
    throw std::system_error(error, std::generic_category(), "bind");
  }

  socklen_t addressLength = sizeof(endpoint_);
  if (::getsockname(descriptor_, reinterpret_cast<sockaddr*>(&endpoint_),
                    &addressLength) < 0) {
    const int error = errno;
    ::close(descriptor_);
    descriptor_ = -1;
    throw std::system_error(error, std::generic_category(), "getsockname");
  }
}

UdpSocket::~UdpSocket() {
  if (descriptor_ >= 0) {
    ::close(descriptor_);
  }
}

UdpSocket::UdpSocket(UdpSocket&& other) noexcept
    : descriptor_(std::exchange(other.descriptor_, -1)),
      endpoint_(other.endpoint_) {}

UdpSocket& UdpSocket::operator=(UdpSocket&& other) noexcept {
  if (this != &other) {
    if (descriptor_ >= 0) {
      ::close(descriptor_);
    }
    descriptor_ = std::exchange(other.descriptor_, -1);
    endpoint_ = other.endpoint_;
  }
  return *this;
}

const sockaddr_in& UdpSocket::endpoint() const noexcept { return endpoint_; }

void UdpSocket::sendTo(const sockaddr_in& destination,
                       std::string_view payload) const {
  const auto sent = ::sendto(
      descriptor_, payload.data(), payload.size(), 0,
      reinterpret_cast<const sockaddr*>(&destination), sizeof(destination));
  if (sent < 0) {
    throw std::system_error(errno, std::generic_category(), "sendto");
  }
  if (static_cast<std::size_t>(sent) != payload.size()) {
    throw std::runtime_error("UDP datagram was not sent in full.");
  }
}

Datagram UdpSocket::receiveFrom(std::chrono::milliseconds timeout) const {
  if (timeout.count() < 0 || timeout.count() > INT_MAX) {
    throw std::invalid_argument("UDP receive timeout is out of range.");
  }

  pollfd descriptor{descriptor_, POLLIN, 0};
  const int ready = ::poll(&descriptor, 1, static_cast<int>(timeout.count()));
  if (ready == 0) {
    throw std::runtime_error("Timed out waiting for a UDP datagram.");
  }
  if (ready < 0) {
    throw std::system_error(errno, std::generic_category(), "poll");
  }
  if ((descriptor.revents & (POLLERR | POLLNVAL)) != 0) {
    throw std::runtime_error("UDP socket reported an error while receiving.");
  }

  std::array<char, 65507> buffer{};
  Datagram datagram;
  socklen_t senderLength = sizeof(datagram.sender);
  const auto received =
      ::recvfrom(descriptor_, buffer.data(), buffer.size(), 0,
                 reinterpret_cast<sockaddr*>(&datagram.sender), &senderLength);
  if (received < 0) {
    throw std::system_error(errno, std::generic_category(), "recvfrom");
  }

  datagram.payload.assign(buffer.data(), static_cast<std::size_t>(received));
  return datagram;
}

bool sameEndpoint(const sockaddr_in& left, const sockaddr_in& right) noexcept {
  return left.sin_family == right.sin_family &&
         left.sin_addr.s_addr == right.sin_addr.s_addr &&
         left.sin_port == right.sin_port;
}

}  // namespace platoon
