#pragma once

// One thin layer over POSIX and Winsock (P17 T6). Every socket is non-blocking. The system
// headers are included in Socket.cpp only, so that who includes this (and TcpLink.hpp) gets none.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "../wire/Bytes.hpp"

namespace eos::net::sock {

// A file descriptor or a SOCKET.
using Handle = std::intptr_t;
inline constexpr Handle kNoHandle = -1;

// Owns one socket and closes it.
class Socket {
public:
  Socket() = default;
  explicit Socket(Handle handle) noexcept : handle_(handle) {}
  Socket(Socket &&other) noexcept : handle_(other.handle_) {
    other.handle_ = kNoHandle;
  }
  Socket &operator=(Socket &&other) noexcept {
    if (this != &other) {
      close();
      handle_ = other.handle_;
      other.handle_ = kNoHandle;
    }
    return *this;
  }
  Socket(const Socket &) = delete;
  Socket &operator=(const Socket &) = delete;
  ~Socket() {
    close();
  }

  [[nodiscard]] bool valid() const noexcept {
    return handle_ != kNoHandle;
  }
  [[nodiscard]] Handle handle() const noexcept {
    return handle_;
  }
  void close() noexcept;

private:
  Handle handle_{kNoHandle};
};

// A system socket address (sockaddr_storage) without the system headers.
struct Address {
  std::array<std::uint8_t, 128> storage{};
  std::uint32_t length{};
};

// The address as text, without the port. An IPv4 address mapped into IPv6 reads as IPv4.
[[nodiscard]] std::string hostText(const Address &address);
[[nodiscard]] std::uint16_t portOf(const Address &address);
// ip is in host order: 127.0.0.1 is 0x7F000001.
[[nodiscard]] Address ipv4Address(std::uint32_t ip, std::uint16_t port);

// Starts Winsock once; true when sockets can be used. Every function below that opens a socket
// or looks a name up calls it.
bool startup();

enum class Io { kOk, kWouldBlock, kClosed };

// Listens on every address: IPv6 and IPv4 on one socket where the system can, else IPv4.
// Port 0 takes a free port. On failure the socket is not valid and error says why.
[[nodiscard]] Socket listenTcp(std::uint16_t port, std::string &error);
// The same on one address of this machine (looked up, which may block); empty: every address.
[[nodiscard]] Socket listenTcp(const std::string &address, std::uint16_t port, std::string &error);
[[nodiscard]] std::uint16_t localPort(const Socket &socket);
// The next waiting connection, non-blocking and without delay; not valid when there is none.
[[nodiscard]] Socket acceptTcp(const Socket &listener, Address &peer);

// Looks host up. It may block for a long time: call it on a thread.
[[nodiscard]] std::vector<Address> lookup(const std::string &host, std::uint16_t port);

enum class Connect { kPending, kDone, kRefused, kUnreachable, kTimedOut, kFailed };
// Starts to connect. kPending or kDone leave a valid socket in socket. When from is not empty,
// it connects from the first address of from that is of the family of to (kFailed with none).
[[nodiscard]] Connect
connectTcp(const Address &to, Socket &socket, const std::vector<Address> &from = {});
// How a pending connect ended, or kPending.
[[nodiscard]] Connect connectResult(const Socket &socket);

// Sends or receives what it can without waiting; done is the number of bytes. kClosed: the
// connection is over (an orderly end or an error). No SIGPIPE.
[[nodiscard]] Io
sendSome(const Socket &socket, const std::uint8_t *data, std::size_t size, std::size_t &done);
[[nodiscard]] Io
receiveSome(const Socket &socket, std::uint8_t *data, std::size_t size, std::size_t &done);
void shutdownSend(const Socket &socket);

// An IPv4 UDP socket that may send broadcasts, bound to port (0: a free one).
[[nodiscard]] Socket openUdp(std::uint16_t port, std::string &error);
// False when the datagram was not handed to the system.
bool sendTo(const Socket &socket, const Address &to, const Bytes &data);
// One datagram. A longer one than size is cut to size or dropped. kWouldBlock: none waits.
// kClosed: an error that concerns one datagram; the socket stays usable.
[[nodiscard]] Io receiveFrom(
    const Socket &socket,
    std::uint8_t *data,
    std::size_t size,
    std::size_t &done,
    Address &from);

// The IPv4 addresses of the interfaces that are up, in host order. broadcast 0: none.
struct Interface {
  std::uint32_t address{};
  std::uint32_t broadcast{};
};
[[nodiscard]] std::vector<Interface> ipv4Interfaces();

} // namespace eos::net::sock
