#ifndef PACKET_ARP
#define PACKET_ARP

#include "mac_addr.hpp"
#include "ip_addr.hpp"

#include <iostream>
#include <cstring>
#include <optional>
#include <span>
#include <cstdint>

#include <netinet/in.h>

namespace sav
{

struct arp_packet_t
{
    uint16_t                 hardType;
    uint16_t                 protType;
    uint8_t                  hardSize;
    uint8_t                  protSize;
    uint16_t                 op;
    MAC                      sendMAC;
    ip                       sendIP;
    MAC                      trgMAC;
    ip                       trgIP;
    std::span<const uint8_t> payload;

    static std::optional<arp_packet_t> decode(std::span<const uint8_t> data)
    {
        if (data.size() < 28)
        {
            return std::nullopt;
        }
        arp_packet_t arp;
        std::memcpy(std::addressof(arp.hardType), data.data() + 0, 2);
        std::memcpy(std::addressof(arp.protType), data.data() + 2, 2);
        std::memcpy(std::addressof(arp.hardSize), data.data() + 4, 1);
        std::memcpy(std::addressof(arp.protSize), data.data() + 5, 1);
        arp.hardType = ntohs(arp.hardType);
        arp.protType = ntohs(arp.protType);

        std::memcpy(std::addressof(arp.op), data.data() + 6, 2);
        arp.op = ntohs(arp.op);
        std::memcpy(std::addressof(arp.sendMAC), data.data() + 8, 6);
        std::memcpy(std::addressof(arp.sendIP), data.data() + 14, 4);
        std::memcpy(std::addressof(arp.trgMAC), data.data() + 18, 6);
        std::memcpy(std::addressof(arp.trgIP), data.data() + 24, 4);
        arp.payload = data.subspan(28);
        return arp;
    }
};

} // namespace sav

#endif
