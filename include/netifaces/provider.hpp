/**
 * Copyright (c) 2019 - Herman Polloni.
 * This code is licensed under MIT license (see LICENSE for details)
 */

#pragma once
#ifndef NETIFACES_PROVIDER_HPP
#define NETIFACES_PROVIDER_HPP

#include <cassert>
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

#include <arpa/inet.h>
#include <sys/socket.h>
#include <ifaddrs.h>

// Should this be for all BSD systems?
#ifdef __APPLE__
#include <netdb.h>
#include <net/if_dl.h>
#endif

#ifdef __linux__
#include <netpacket/packet.h>
#include <net/ethernet.h>
#include <iomanip>
#include <sstream>
#endif

#include "basic_types.hpp"

namespace netifaces {
    namespace NetworkInterfaceProvider {
        namespace internal {
            struct InterfaceEntry {
                std::string name;
                NetworkAddress address;
            };

            inline NetworkProto convertToProto(sa_family_t family) {
                switch(family) {
                    case AF_INET:
                        return NetworkProto::IPv4;
                    case AF_INET6:
                        return NetworkProto::IPv6;
#ifdef __APPLE__
                    case AF_LINK:
                        return NetworkProto::ETHERNET;
#endif
#ifdef __linux__
                    case AF_PACKET:
                        return NetworkProto::ETHERNET;
#endif
                    default:
                        return NetworkProto::UNKNOWN;
                }
            }

            inline socklen_t socklen(const sockaddr* sa) {
                assert(sa != nullptr && "sockaddr must not be null");
                if (sa == nullptr) {
                    return 0;
                }

                switch(sa->sa_family) {
                    case AF_INET:
                        return sizeof(sockaddr_in);
                    case AF_INET6:
                        return sizeof(sockaddr_in6);
#ifdef __APPLE__
                    case AF_LINK:
                        return sizeof(sockaddr_dl);
#endif
                    default:
                        assert(false && "unsupported sockaddr family");
                        return 0;
                }
            }

#ifdef __linux__
            inline NetworkAddress convertToAddress(const sockaddr* sa) {
                if (sa == nullptr) {
                    return NetworkAddress(NetworkProto::UNKNOWN, "UNKNOWN_ADDRESS");
                }

                auto proto = convertToProto(sa->sa_family);

                if (proto == NetworkProto::IPv4) {
                    char inet_addr[INET_ADDRSTRLEN] = {0};
                    auto sin = reinterpret_cast<const sockaddr_in*>(sa);
                    if (inet_ntop(sa->sa_family, &(sin->sin_addr), inet_addr, INET_ADDRSTRLEN) == nullptr) {
                        return NetworkAddress(proto, "UNKNOWN_ADDRESS");
                    }
                    return NetworkAddress(proto, inet_addr);
                }

                if (proto == NetworkProto::IPv6) {
                    char inet_addr[INET6_ADDRSTRLEN] = {0};
                    auto sin = reinterpret_cast<const sockaddr_in6*>(sa);
                    if (inet_ntop(sa->sa_family, &(sin->sin6_addr), inet_addr, INET6_ADDRSTRLEN) == nullptr) {
                        return NetworkAddress(proto, "UNKNOWN_ADDRESS");
                    }
                    return NetworkAddress(proto, inet_addr);
                }

                if (proto == NetworkProto::ETHERNET) {
                    auto sll = reinterpret_cast<const sockaddr_ll*>(sa);
                    std::ostringstream ostr;
                    ostr << std::hex;
                    for (int i = 0; i < 6; ++i) {
                        ostr << std::setw(2) << std::setfill('0')
                            << static_cast<unsigned int>(sll->sll_addr[i]) << (i < 5 ? ":" : "");
                    }
                    return NetworkAddress(proto, ostr.str());
                }
                return NetworkAddress(proto, "UNKNOWN_ADDRESS");
            }
#endif

#ifdef __APPLE__
            inline NetworkAddress convertToAddress(const sockaddr* sa) {
                if (sa == nullptr) {
                    return NetworkAddress(NetworkProto::UNKNOWN, "UNKNOWN_ADDRESS");
                }

                auto proto = convertToProto(sa->sa_family);

                if (proto != NetworkProto::UNKNOWN) {
                    socklen_t len = socklen(sa);
                    if (len == 0) {
                        return NetworkAddress(proto, "UNKNOWN_ADDRESS");
                    }

                    char buf[NI_MAXHOST] = {0};
                    if (getnameinfo(sa, len, buf, NI_MAXHOST, NULL, 0, NI_NUMERICHOST) != 0) {
                        return NetworkAddress(proto, "UNKNOWN_ADDRESS");
                    }
                    return NetworkAddress(proto, buf);
                }

                return NetworkAddress(proto, "UNKNOWN_ADDRESS");
            }
#endif

            inline NetworkInterfaces groupInterfaces(const std::vector<InterfaceEntry>& entries) {
                std::unordered_map<std::string, std::size_t> index;
                NetworkInterfaces interfaces;

                for (const auto& entry : entries) {
                    auto found = index.find(entry.name);
                    if (found == index.end()) {
                        const std::size_t position = interfaces.size();
                        index.emplace(entry.name, position);
                        interfaces.emplace_back(entry.name);
                        interfaces.back().add(NetworkAddress(entry.address));
                    } else {
                        interfaces[found->second].add(NetworkAddress(entry.address));
                    }
                }

                return interfaces;
            }
        }

        inline NetworkInterfaces interfaces() {
            ifaddrs* ifaddr = nullptr;
            if (getifaddrs(&ifaddr) != 0 || ifaddr == nullptr) {
                return NetworkInterfaces{};
            }

            std::vector<internal::InterfaceEntry> entries;
            for (ifaddrs* ifa = ifaddr; ifa != nullptr; ifa = ifa->ifa_next) {
                if (ifa->ifa_name == nullptr || ifa->ifa_addr == nullptr) {
                    continue;
                }
                entries.push_back(internal::InterfaceEntry{
                    ifa->ifa_name,
                    internal::convertToAddress(ifa->ifa_addr)
                });
            }
            freeifaddrs(ifaddr);

            return internal::groupInterfaces(entries);
        }
    }
}

#endif
