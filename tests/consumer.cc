#include "netifaces/netifaces.hpp"

#include <iostream>

int main() {
    const auto interfaces = netifaces::interfaces();
    std::size_t address_count = 0;
    for (const auto& iface : interfaces) {
        const std::string& name = iface.name();
        const auto& addrs = iface.addrs();
        if (name.empty()) {
            continue;
        }
        for (const auto& addr : addrs) {
            const netifaces::NetworkProto proto = addr.proto();
            const std::string& value = addr.str();
            if (proto != netifaces::NetworkProto::UNKNOWN || !value.empty()) {
                ++address_count;
            }
        }
    }
    std::cout << interfaces.size() << " interfaces, "
              << address_count << " addresses" << std::endl;
    return 0;
}
