#include "Socket.hpp"

#include <algorithm>
#include <cstring>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>

#include <iphlpapi.h>
#else
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#endif

namespace eos::net::sock {

namespace {

#ifdef _WIN32
using Native = SOCKET;
using Length = int;

int lastError() {
  return WSAGetLastError();
}
bool wouldBlock(int error) {
  return error == WSAEWOULDBLOCK;
}
bool connectPending(int error) {
  return error == WSAEWOULDBLOCK || error == WSAEINPROGRESS;
}
Connect connectFailure(int error) {
  switch (error) {
  case WSAECONNREFUSED:
    return Connect::kRefused;
  case WSAENETUNREACH:
  case WSAEHOSTUNREACH:
  case WSAENETDOWN:
  case WSAEADDRNOTAVAIL:
    return Connect::kUnreachable;
  case WSAETIMEDOUT:
    return Connect::kTimedOut;
  default:
    return Connect::kFailed;
  }
}
bool addressInUse(int error) {
  return error == WSAEADDRINUSE || error == WSAEACCES;
}
constexpr int kSendFlags = 0;
#else
using Native = int;
using Length = socklen_t;

int lastError() {
  return errno;
}
bool wouldBlock(int error) {
  return error == EAGAIN || error == EWOULDBLOCK || error == EINTR;
}
bool connectPending(int error) {
  return error == EINPROGRESS || error == EINTR;
}
Connect connectFailure(int error) {
  switch (error) {
  case ECONNREFUSED:
    return Connect::kRefused;
  case ENETUNREACH:
  case EHOSTUNREACH:
  case ENETDOWN:
  case EADDRNOTAVAIL:
    return Connect::kUnreachable;
  case ETIMEDOUT:
    return Connect::kTimedOut;
  default:
    return Connect::kFailed;
  }
}
bool addressInUse(int error) {
  return error == EADDRINUSE;
}
#ifdef MSG_NOSIGNAL
constexpr int kSendFlags = MSG_NOSIGNAL;
#else
constexpr int kSendFlags = 0;
#endif
#endif

static_assert(sizeof(sockaddr_storage) <= sizeof(Address::storage), "Address is too small");

Native native(const Socket &socket) {
  return static_cast<Native>(socket.handle());
}

sockaddr_storage load(const Address &address) {
  sockaddr_storage storage{};
  std::memcpy(&storage, address.storage.data(), sizeof(storage));
  return storage;
}

Address store(const void *source, std::size_t length) {
  Address address;
  address.length = static_cast<std::uint32_t>(std::min(length, address.storage.size()));
  std::memcpy(address.storage.data(), source, address.length);
  return address;
}

bool setNonBlocking(Native fd) {
#ifdef _WIN32
  u_long on = 1;
  return ioctlsocket(fd, FIONBIO, &on) == 0;
#else
  const int flags = fcntl(fd, F_GETFL, 0);
  return flags >= 0 && fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
#endif
}

bool setOption(Native fd, int level, int name, int value) {
  return setsockopt(
             fd,
             level,
             name,
             reinterpret_cast<const char *>(&value),
             static_cast<Length>(sizeof(value))) == 0;
}

Socket openSocket(int family, int type, int protocol) {
  const Native fd = ::socket(family, type, protocol);
#ifdef _WIN32
  if (fd == INVALID_SOCKET)
    return {};
#else
  if (fd < 0)
    return {};
#endif
  return Socket(static_cast<Handle>(fd));
}

// Who else may bind a listener's port. Windows: nobody. Linux: a restarted host gets its port
// back while old connections linger (TCP only: two UDP sockets must not share a port).
void claimPort(Native fd, bool stream) {
#ifdef _WIN32
  (void)stream;
  setOption(fd, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, 1);
#else
  if (stream)
    setOption(fd, SOL_SOCKET, SO_REUSEADDR, 1);
#endif
}

std::string bindError(std::uint16_t port, int error) {
  if (addressInUse(error))
    return "Port " + std::to_string(port) + " is already in use.";
  return "Port " + std::to_string(port) + " cannot be opened.";
}

} // namespace

bool startup() {
#ifdef _WIN32
  static const bool started = [] {
    WSADATA data{};
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
  }();
  return started;
#else
  return true;
#endif
}

void Socket::close() noexcept {
  if (handle_ == kNoHandle)
    return;
#ifdef _WIN32
  closesocket(static_cast<Native>(handle_));
#else
  ::close(static_cast<Native>(handle_));
#endif
  handle_ = kNoHandle;
}

std::string hostText(const Address &address) {
  if (!startup() || address.length == 0)
    return {};
  const sockaddr_storage storage = load(address);
  char host[NI_MAXHOST] = {};
  if (getnameinfo(
          reinterpret_cast<const sockaddr *>(&storage),
          static_cast<Length>(address.length),
          host,
          sizeof(host),
          nullptr,
          0,
          NI_NUMERICHOST) != 0)
    return {};
  std::string text = host;
  const std::string mapped = "::ffff:";
  if (text.rfind(mapped, 0) == 0 && text.find('.') != std::string::npos)
    text.erase(0, mapped.size());
  return text;
}

std::uint16_t portOf(const Address &address) {
  const sockaddr_storage storage = load(address);
  if (storage.ss_family == AF_INET) {
    sockaddr_in in{};
    std::memcpy(&in, &storage, sizeof(in));
    return ntohs(in.sin_port);
  }
  if (storage.ss_family == AF_INET6) {
    sockaddr_in6 in{};
    std::memcpy(&in, &storage, sizeof(in));
    return ntohs(in.sin6_port);
  }
  return 0;
}

Address ipv4Address(std::uint32_t ip, std::uint16_t port) {
  sockaddr_in in{};
  in.sin_family = AF_INET;
  in.sin_port = htons(port);
  in.sin_addr.s_addr = htonl(ip);
  return store(&in, sizeof(in));
}

Socket listenTcp(std::uint16_t port, std::string &error) {
  error.clear();
  if (!startup()) {
    error = "The network cannot be used.";
    return {};
  }
  bool dual = true;
  Socket socket = openSocket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
  if (!socket.valid() || !setOption(native(socket), IPPROTO_IPV6, IPV6_V6ONLY, 0)) {
    dual = false;
    socket = openSocket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  }
  if (!socket.valid()) {
    error = "The network cannot be used.";
    return {};
  }
  claimPort(native(socket), true);

  sockaddr_storage storage{};
  Length length{};
  if (dual) {
    sockaddr_in6 in{};
    in.sin6_family = AF_INET6;
    in.sin6_port = htons(port);
    in.sin6_addr = in6addr_any;
    std::memcpy(&storage, &in, sizeof(in));
    length = static_cast<Length>(sizeof(in));
  } else {
    sockaddr_in in{};
    in.sin_family = AF_INET;
    in.sin_port = htons(port);
    in.sin_addr.s_addr = htonl(INADDR_ANY);
    std::memcpy(&storage, &in, sizeof(in));
    length = static_cast<Length>(sizeof(in));
  }
  if (bind(native(socket), reinterpret_cast<const sockaddr *>(&storage), length) != 0 ||
      listen(native(socket), SOMAXCONN) != 0 || !setNonBlocking(native(socket))) {
    error = bindError(port, lastError());
    return {};
  }
  return socket;
}

Socket listenTcp(const std::string &address, std::uint16_t port, std::string &error) {
  if (address.empty())
    return listenTcp(port, error);
  error.clear();
  const std::vector<Address> found = lookup(address, port);
  if (found.empty()) {
    error = "\"" + address + "\" is not an address.";
    return {};
  }
  const sockaddr_storage storage = load(found.front());
  Socket socket = openSocket(storage.ss_family, SOCK_STREAM, IPPROTO_TCP);
  if (!socket.valid()) {
    error = "The network cannot be used.";
    return {};
  }
  // "::" takes IPv4 too, where the system can.
  if (storage.ss_family == AF_INET6)
    setOption(native(socket), IPPROTO_IPV6, IPV6_V6ONLY, 0);
  claimPort(native(socket), true);
  if (bind(
          native(socket),
          reinterpret_cast<const sockaddr *>(&storage),
          static_cast<Length>(found.front().length)) != 0 ||
      listen(native(socket), SOMAXCONN) != 0 || !setNonBlocking(native(socket))) {
    error = bindError(port, lastError());
    return {};
  }
  return socket;
}

std::uint16_t localPort(const Socket &socket) {
  sockaddr_storage storage{};
  Length length = static_cast<Length>(sizeof(storage));
  if (!socket.valid() ||
      getsockname(native(socket), reinterpret_cast<sockaddr *>(&storage), &length) != 0)
    return 0;
  return portOf(store(&storage, static_cast<std::size_t>(length)));
}

Socket acceptTcp(const Socket &listener, Address &peer) {
  sockaddr_storage storage{};
  Length length = static_cast<Length>(sizeof(storage));
  const Native fd = accept(native(listener), reinterpret_cast<sockaddr *>(&storage), &length);
#ifdef _WIN32
  if (fd == INVALID_SOCKET)
    return {};
#else
  if (fd < 0)
    return {};
#endif
  Socket socket(static_cast<Handle>(fd));
  if (!setNonBlocking(fd))
    return {};
  setOption(fd, IPPROTO_TCP, TCP_NODELAY, 1);
  peer = store(&storage, static_cast<std::size_t>(length));
  return socket;
}

std::vector<Address> lookup(const std::string &host, std::uint16_t port) {
  std::vector<Address> addresses;
  if (!startup())
    return addresses;
  addrinfo hints{};
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_protocol = IPPROTO_TCP;
  addrinfo *list = nullptr;
  if (getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &list) != 0)
    return addresses;
  for (const addrinfo *entry = list; entry != nullptr; entry = entry->ai_next)
    addresses.push_back(store(entry->ai_addr, static_cast<std::size_t>(entry->ai_addrlen)));
  freeaddrinfo(list);
  return addresses;
}

Connect connectTcp(const Address &to, Socket &socket, const std::vector<Address> &from) {
  if (!startup())
    return Connect::kFailed;
  const sockaddr_storage storage = load(to);
  Socket made = openSocket(storage.ss_family, SOCK_STREAM, IPPROTO_TCP);
  if (!made.valid() || !setNonBlocking(native(made)))
    return Connect::kFailed;
  setOption(native(made), IPPROTO_TCP, TCP_NODELAY, 1);
  if (!from.empty()) {
    bool bound = false;
    for (const Address &source : from) {
      const sockaddr_storage mine = load(source);
      if (mine.ss_family != storage.ss_family)
        continue;
      bound = bind(
                  native(made),
                  reinterpret_cast<const sockaddr *>(&mine),
                  static_cast<Length>(source.length)) == 0;
      break;
    }
    if (!bound)
      return Connect::kFailed;
  }
  if (connect(
          native(made),
          reinterpret_cast<const sockaddr *>(&storage),
          static_cast<Length>(to.length)) == 0) {
    socket = std::move(made);
    return Connect::kDone;
  }
  const int error = lastError();
  if (!connectPending(error))
    return connectFailure(error);
  socket = std::move(made);
  return Connect::kPending;
}

Connect connectResult(const Socket &socket) {
#ifdef _WIN32
  WSAPOLLFD item{};
  item.fd = native(socket);
  item.events = POLLWRNORM;
  const int ready = WSAPoll(&item, 1, 0);
#else
  pollfd item{};
  item.fd = native(socket);
  item.events = POLLOUT;
  const int ready = poll(&item, 1, 0);
#endif
  if (ready == 0)
    return Connect::kPending;
  if (ready < 0)
    return wouldBlock(lastError()) ? Connect::kPending : Connect::kFailed;
  int error = 0;
  Length length = static_cast<Length>(sizeof(error));
  if (getsockopt(native(socket), SOL_SOCKET, SO_ERROR, reinterpret_cast<char *>(&error), &length) !=
      0)
    return Connect::kFailed;
  if (error != 0)
    return connectFailure(error);
  return (item.revents & (POLLERR | POLLHUP | POLLNVAL)) != 0 ? Connect::kFailed : Connect::kDone;
}

Io sendSome(const Socket &socket, const std::uint8_t *data, std::size_t size, std::size_t &done) {
  done = 0;
  const auto count = send(
      native(socket),
      reinterpret_cast<const char *>(data),
      static_cast<Length>(std::min<std::size_t>(size, 1U << 20U)),
      kSendFlags);
  if (count >= 0) {
    done = static_cast<std::size_t>(count);
    return Io::kOk;
  }
  return wouldBlock(lastError()) ? Io::kWouldBlock : Io::kClosed;
}

Io receiveSome(const Socket &socket, std::uint8_t *data, std::size_t size, std::size_t &done) {
  done = 0;
  const auto count =
      recv(native(socket), reinterpret_cast<char *>(data), static_cast<Length>(size), 0);
  if (count > 0) {
    done = static_cast<std::size_t>(count);
    return Io::kOk;
  }
  if (count == 0)
    return Io::kClosed;
  return wouldBlock(lastError()) ? Io::kWouldBlock : Io::kClosed;
}

void shutdownSend(const Socket &socket) {
#ifdef _WIN32
  shutdown(native(socket), SD_SEND);
#else
  shutdown(native(socket), SHUT_WR);
#endif
}

Socket openUdp(std::uint16_t port, std::string &error) {
  error.clear();
  if (!startup()) {
    error = "The network cannot be used.";
    return {};
  }
  Socket socket = openSocket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (!socket.valid() || !setOption(native(socket), SOL_SOCKET, SO_BROADCAST, 1)) {
    error = "The network cannot be used.";
    return {};
  }
  claimPort(native(socket), false);
  const sockaddr_storage storage = load(ipv4Address(0, port));
  if (bind(
          native(socket),
          reinterpret_cast<const sockaddr *>(&storage),
          static_cast<Length>(sizeof(sockaddr_in))) != 0 ||
      !setNonBlocking(native(socket))) {
    error = bindError(port, lastError());
    return {};
  }
  return socket;
}

bool sendTo(const Socket &socket, const Address &to, const Bytes &data) {
  const sockaddr_storage storage = load(to);
  const auto count = sendto(
      native(socket),
      reinterpret_cast<const char *>(data.data()),
      static_cast<Length>(data.size()),
      kSendFlags,
      reinterpret_cast<const sockaddr *>(&storage),
      static_cast<Length>(to.length));
  return count >= 0 && static_cast<std::size_t>(count) == data.size();
}

Io receiveFrom(
    const Socket &socket,
    std::uint8_t *data,
    std::size_t size,
    std::size_t &done,
    Address &from) {
  done = 0;
  sockaddr_storage storage{};
  Length length = static_cast<Length>(sizeof(storage));
  const auto count = recvfrom(
      native(socket),
      reinterpret_cast<char *>(data),
      static_cast<Length>(size),
      0,
      reinterpret_cast<sockaddr *>(&storage),
      &length);
  if (count < 0)
    return wouldBlock(lastError()) ? Io::kWouldBlock : Io::kClosed;
  done = static_cast<std::size_t>(count);
  from = store(&storage, static_cast<std::size_t>(length));
  return Io::kOk;
}

std::vector<Interface> ipv4Interfaces() {
  std::vector<Interface> found;
  if (!startup())
    return found;
#ifdef _WIN32
  const ULONG flags = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
  ULONG size = 16 * 1024;
  std::vector<std::uint64_t> buffer; // 64-bit words: the entries need the alignment
  ULONG result = ERROR_BUFFER_OVERFLOW;
  for (int attempt = 0; attempt < 3 && result == ERROR_BUFFER_OVERFLOW; ++attempt) {
    buffer.assign(size / sizeof(std::uint64_t) + 1, 0);
    result = GetAdaptersAddresses(
        AF_INET, flags, nullptr, reinterpret_cast<IP_ADAPTER_ADDRESSES *>(buffer.data()), &size);
  }
  if (result != NO_ERROR)
    return found;
  for (const auto *adapter = reinterpret_cast<const IP_ADAPTER_ADDRESSES *>(buffer.data());
       adapter != nullptr;
       adapter = adapter->Next) {
    if (adapter->OperStatus != IfOperStatusUp)
      continue;
    for (const auto *unicast = adapter->FirstUnicastAddress; unicast != nullptr;
         unicast = unicast->Next) {
      if (unicast->Address.lpSockaddr->sa_family != AF_INET)
        continue;
      sockaddr_in in{};
      std::memcpy(&in, unicast->Address.lpSockaddr, sizeof(in));
      Interface entry;
      entry.address = ntohl(in.sin_addr.s_addr);
      const unsigned prefix = unicast->OnLinkPrefixLength;
      if (adapter->IfType != IF_TYPE_SOFTWARE_LOOPBACK && prefix > 0 && prefix < 31)
        entry.broadcast = entry.address | (0xFFFFFFFFU >> prefix);
      found.push_back(entry);
    }
  }
#else
  ifaddrs *list = nullptr;
  if (getifaddrs(&list) != 0)
    return found;
  for (const ifaddrs *it = list; it != nullptr; it = it->ifa_next) {
    if (it->ifa_addr == nullptr || it->ifa_addr->sa_family != AF_INET ||
        (it->ifa_flags & IFF_UP) == 0)
      continue;
    sockaddr_in in{};
    std::memcpy(&in, it->ifa_addr, sizeof(in));
    Interface entry;
    entry.address = ntohl(in.sin_addr.s_addr);
    if ((it->ifa_flags & IFF_BROADCAST) != 0 && it->ifa_broadaddr != nullptr) {
      sockaddr_in broadcast{};
      std::memcpy(&broadcast, it->ifa_broadaddr, sizeof(broadcast));
      entry.broadcast = ntohl(broadcast.sin_addr.s_addr);
    }
    found.push_back(entry);
  }
  freeifaddrs(list);
#endif
  return found;
}

} // namespace eos::net::sock
