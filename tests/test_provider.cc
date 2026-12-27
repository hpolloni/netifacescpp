#include "netifaces/provider.hpp"

#include <cstring>
#include <iostream>
#include <string>
#include <vector>

namespace internal = netifaces::NetworkInterfaceProvider::internal;
using netifaces::NetworkAddress;
using netifaces::NetworkProto;

namespace {
int failures = 0;

void expect(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << std::endl;
        ++failures;
    }
}
}

int main() {
    expect(internal::convertToProto(AF_INET) == NetworkProto::IPv4, "AF_INET maps to IPv4");
    expect(internal::convertToProto(AF_INET6) == NetworkProto::IPv6, "AF_INET6 maps to IPv6");
    expect(
        internal::convertToProto(static_cast<sa_family_t>(AF_UNSPEC)) == NetworkProto::UNKNOWN,
        "AF_UNSPEC maps to UNKNOWN");

#ifdef __linux__
    expect(internal::convertToProto(AF_PACKET) == NetworkProto::ETHERNET, "AF_PACKET maps to ETHERNET");
#endif
#ifdef __APPLE__
    expect(internal::convertToProto(AF_LINK) == NetworkProto::ETHERNET, "AF_LINK maps to ETHERNET");
#endif

    sockaddr_in ipv4{};
    ipv4.sin_family = AF_INET;
#ifdef __APPLE__
    ipv4.sin_len = sizeof(sockaddr_in);
#endif
    expect(inet_pton(AF_INET, "192.0.2.1", &ipv4.sin_addr) == 1, "construct IPv4 address");
    expect(
        internal::socklen(reinterpret_cast<const sockaddr*>(&ipv4)) == sizeof(sockaddr_in),
        "socklen for AF_INET");
    const auto ipv4Address = internal::convertToAddress(reinterpret_cast<const sockaddr*>(&ipv4));
    expect(ipv4Address.proto() == NetworkProto::IPv4, "IPv4 conversion preserves proto");
    expect(ipv4Address.str() == "192.0.2.1", "IPv4 conversion formats address");

    sockaddr_in6 ipv6{};
    ipv6.sin6_family = AF_INET6;
#ifdef __APPLE__
    ipv6.sin6_len = sizeof(sockaddr_in6);
#endif
    expect(inet_pton(AF_INET6, "2001:db8::1", &ipv6.sin6_addr) == 1, "construct IPv6 address");
    expect(
        internal::socklen(reinterpret_cast<const sockaddr*>(&ipv6)) == sizeof(sockaddr_in6),
        "socklen for AF_INET6");
    const auto ipv6Address = internal::convertToAddress(reinterpret_cast<const sockaddr*>(&ipv6));
    expect(ipv6Address.proto() == NetworkProto::IPv6, "IPv6 conversion preserves proto");
    expect(ipv6Address.str() == "2001:db8::1", "IPv6 conversion formats address");

    sockaddr_storage unknown{};
    unknown.ss_family = static_cast<sa_family_t>(AF_UNSPEC);
    expect(internal::socklen(nullptr) == 0, "socklen rejects null");
    expect(
        internal::socklen(reinterpret_cast<const sockaddr*>(&unknown)) == 0,
        "socklen for unsupported family is zero");

    const auto unknownAddress = internal::convertToAddress(reinterpret_cast<const sockaddr*>(&unknown));
    expect(unknownAddress.proto() == NetworkProto::UNKNOWN, "unknown family converts to UNKNOWN");
    expect(unknownAddress.str() == "UNKNOWN_ADDRESS", "unknown family has fallback string");

    const auto nullAddress = internal::convertToAddress(nullptr);
    expect(nullAddress.proto() == NetworkProto::UNKNOWN, "null address converts to UNKNOWN");
    expect(nullAddress.str() == "UNKNOWN_ADDRESS", "null address has fallback string");

#ifdef __linux__
    sockaddr_ll ethernet{};
    ethernet.sll_family = AF_PACKET;
    ethernet.sll_halen = 6;
    const unsigned char mac[6] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01};
    std::memcpy(ethernet.sll_addr, mac, sizeof(mac));
    const auto ethernetAddress = internal::convertToAddress(
        reinterpret_cast<const sockaddr*>(&ethernet));
    expect(ethernetAddress.proto() == NetworkProto::ETHERNET, "Ethernet conversion preserves proto");
    expect(ethernetAddress.str() == "02:00:00:00:00:01", "Ethernet conversion formats address");
#endif

#ifdef __APPLE__
    sockaddr_dl link{};
    link.sdl_family = AF_LINK;
    link.sdl_len = sizeof(sockaddr_dl);
    expect(
        internal::socklen(reinterpret_cast<const sockaddr*>(&link)) == sizeof(sockaddr_dl),
        "socklen for AF_LINK");
#endif

    std::vector<internal::InterfaceEntry> entries;
    entries.push_back(internal::InterfaceEntry{
        "eth0", NetworkAddress(NetworkProto::IPv4, "192.0.2.1")});
    entries.push_back(internal::InterfaceEntry{
        "lo", NetworkAddress(NetworkProto::IPv6, "::1")});
    entries.push_back(internal::InterfaceEntry{
        "eth0", NetworkAddress(NetworkProto::IPv6, "2001:db8::1")});

    const auto grouped = internal::groupInterfaces(entries);
    expect(grouped.size() == 2, "grouping deduplicates interface names");
    if (grouped.size() == 2) {
        expect(grouped[0].name() == "eth0", "grouping preserves first interface order");
        expect(grouped[0].addrs().size() == 2, "grouping appends duplicate interface addresses");
        if (grouped[0].addrs().size() == 2) {
            expect(grouped[0].addrs()[0].str() == "192.0.2.1", "first address preserved");
            expect(grouped[0].addrs()[1].str() == "2001:db8::1", "second address appended");
        }
        expect(grouped[1].name() == "lo", "distinct interface preserved");
        expect(grouped[1].addrs().size() == 1, "distinct interface has one address");
    }

    const auto empty = internal::groupInterfaces(std::vector<internal::InterfaceEntry>{});
    expect(empty.empty(), "grouping empty input returns empty output");

    return failures == 0 ? 0 : 1;
}
