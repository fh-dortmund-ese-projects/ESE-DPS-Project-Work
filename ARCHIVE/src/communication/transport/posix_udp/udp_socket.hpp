#pragma once

#include <chrono>
#include <string>
#include <string_view>

#include <netinet/in.h>

namespace platoon {

struct Datagram {
  std::string payload;
  sockaddr_in sender{};
};

class UdpSocket {
 public:
  UdpSocket();
  ~UdpSocket();

  UdpSocket(const UdpSocket&) = delete;
  UdpSocket& operator=(const UdpSocket&) = delete;
  UdpSocket(UdpSocket&& other) noexcept;
  UdpSocket& operator=(UdpSocket&& other) noexcept;

  const sockaddr_in& endpoint() const noexcept;
  void sendTo(const sockaddr_in& destination, std::string_view payload) const;
  Datagram receiveFrom(std::chrono::milliseconds timeout) const;

 private:
  int descriptor_{-1};
  sockaddr_in endpoint_{};
};

bool sameEndpoint(const sockaddr_in& left, const sockaddr_in& right) noexcept;

}  // namespace platoon
