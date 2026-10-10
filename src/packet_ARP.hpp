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

class PacketARP
{
public:
    static std::optional<PacketARP> parse(std::span<const uint8_t> data)
    {
        if (data.size() < 28)
        {
            return std::nullopt;
        }
        PacketARP arp;
        if (!arp.hardType) { arp.hardType.emplace(); }
        if (!arp.protType) { arp.protType.emplace(); }
        if (!arp.hardSize) { arp.hardSize.emplace(); }
        if (!arp.protSize) { arp.protSize.emplace(); }
        if (!arp.op)       { arp.op.emplace(); }
        if (!arp.sendMAC)  { arp.sendMAC.emplace(); }
        if (!arp.sendIP)   { arp.sendIP.emplace(); }
        if (!arp.trgMAC)   { arp.trgMAC.emplace(); }
        if (!arp.trgIP)    { arp.trgIP.emplace(); }
        std::memcpy(std::addressof(*arp.hardType), data.data() + 0, 2);
        std::memcpy(std::addressof(*arp.protType), data.data() + 2, 2);
        std::memcpy(std::addressof(*arp.hardSize), data.data() + 4, 1);
        std::memcpy(std::addressof(*arp.protSize), data.data() + 5, 1);
        *arp.hardType = ntohs(*arp.hardType);
        *arp.protType = ntohs(*arp.protType);

        std::memcpy(std::addressof(*arp.op), data.data() + 6, 2);
        arp.op = ntohs(*arp.op);
        std::memcpy(std::addressof(*arp.sendMAC), data.data() + 8, 6);
        std::memcpy(std::addressof(*arp.sendIP), data.data() + 14, 4);
        std::memcpy(std::addressof(*arp.trgMAC), data.data() + 18, 6);
        std::memcpy(std::addressof(*arp.trgIP), data.data() + 24, 4);
        return arp;
    }
    uint16_t& refHardwareType() { return hardType.value(); }
    std::optional<uint16_t> getHardwareType() noexcept { return hardType; }

    uint16_t& refProtocolType() { return protType.value(); }
    std::optional<uint16_t> getProtocolType() noexcept { return protType; }

    uint8_t& refHardwareSize() { return hardSize.value(); }
    std::optional<uint8_t> getHardwareSize() noexcept { return hardSize; }

    uint8_t& refProtocolSize() { return protSize.value(); }
    std::optional<uint8_t> getProtocolSize() noexcept { return protSize; }

    uint16_t& refOpcode() { return op.value(); }
    std::optional<uint16_t> getOpcode() noexcept { return op; }

    MAC& refSenderMACaddr() { return sendMAC.value(); }
    std::optional<MAC> getSenderMACaddr() noexcept { return sendMAC; }

    ip& refSenderIPaddr() { return sendIP.value(); }
    std::optional<ip> getSenderIPaddr() noexcept { return sendIP; }

    MAC& refTargetMACaddr() { return trgMAC.value(); }
    std::optional<MAC> getTargetMACaddr() noexcept { return trgMAC; }

    ip& refTargetIPaddr() { return trgIP.value(); }
    std::optional<ip> getTargetIPaddr() noexcept { return trgIP; }
private:
    std::optional<uint16_t> hardType;
    std::optional<uint16_t> protType;
    std::optional<uint8_t>  hardSize;
    std::optional<uint8_t>  protSize;
    std::optional<uint16_t> op;
    std::optional<MAC>      sendMAC;
    std::optional<ip>       sendIP;
    std::optional<MAC>      trgMAC;
    std::optional<ip>       trgIP;
};

} // namespace sav
#endif
