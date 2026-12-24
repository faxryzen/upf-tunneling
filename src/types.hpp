#ifndef TYPES_HPP
#define TYPES_HPP

#include <iostream>
#include <iomanip>
#include <cstring>
#include <format>
#include <cstdint>
#include <array>

#include <linux/if_ether.h>
#include <netinet/in.h>

#include <med/med.hpp>

namespace protocol {
struct mac_addr: med::value<med::bytes<6>> {
    std::string print() const {
        uint64_t v = this->get();
        std::ostringstream out;
        out << std::hex << std::setw(2) << std::setfill('0') << int((v >> ((5) * 8)) & 0xFF);
        for (int i = 1; i < 6; ++i) {
            uint8_t b = (v >> ((5 - i) * 8)) & 0xFF;
            out << ':' << std::hex << std::setw(2) << std::setfill('0') << int(b);
        }
        return out.str();
    }

    void setMAC(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e, uint8_t f) {
        uint64_t v = (uint64_t(a) << 40) | (uint64_t(b) << 32) | (uint64_t(c) << 24)
                   | (uint64_t(d) << 16) | (uint64_t(e) <<  8) |  uint64_t(f);
        this->set(v); // i hate c++
    }

    std::array<uint8_t, 6> asArray() const {
        uint64_t v = this->get();
        return {
            uint8_t(v >> 40), uint8_t(v >> 32), uint8_t(v >> 24),
            uint8_t(v >> 16), uint8_t(v >>  8), uint8_t(v)
        };
    }
};

struct ipv4_addr: med::value<med::bytes<4>> {
    std::string print() const {
        uint32_t d = this->get();
        return std::format("{}.{}.{}.{}", (d >> 24) & 0xFF,(d >> 16) & 0xFF,(d >> 8) & 0xFF, d & 0xFF);
    }

    void setip(uint8_t a, uint8_t b, uint8_t c, uint8_t d) {
        uint32_t v = (uint32_t(a) << 24) | (uint32_t(b) << 16) | (uint32_t(c) <<  8) |  uint32_t(d);
        this->set(v);
    }

    std::array<uint8_t, 4> asArray() const {
        uint32_t v = this->get();
        return {uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >>  8), uint8_t(v)};
    }

    bool inSubnet(uint8_t a, uint8_t b, uint8_t c) const {
        uint32_t v = this->get();
        return uint8_t(v >> 24) == a && uint8_t(v >> 16) == b && uint8_t(v >>  8) == c;
    }
};

namespace ethernet {
namespace ie {
struct dst_mac     : protocol::mac_addr {};
struct src_mac     : protocol::mac_addr {};
struct type        : med::value<uint16_t> {};
struct unsupported : med::octet_string<> {};
struct any_tag     : med::value<uint16_t>
{
    static constexpr char const* name() { return "Any"; }
    static constexpr bool match(value_type) { return true; }
};
template <uint16_t TAG>
using T = med::value<med::fixed<TAG, uint16_t>>;
struct payload: med::choice<
    med::mandatory<T<ETH_P_ARP>, protocol::arp::packet>,
    med::mandatory<T<ETH_P_IP>,  protocol::ipv4::packet>,
    med::mandatory<any_tag, unsupported>>
{};
}  // namespace ie
struct frame: med::sequence<
    med::mandatory<ie::dst_mac>,
    med::mandatory<ie::src_mac>,
    med::mandatory<ie::payload>>
{};
}  // namespace ethernet

namespace arp {
namespace ie {
struct hardware_type : med::value<uint16_t> {};
struct protocol_type : med::value<uint16_t> {};
struct hardware_size : med::value<uint8_t> {};
struct protocol_size : med::value<uint8_t> {};
struct opcode        : med::value<uint16_t> {};
struct sender_mac    : protocol::mac_addr {};
struct target_mac    : protocol::mac_addr {};
struct sender_ip     : protocol::ipv4_addr {};
struct target_ip     : protocol::ipv4_addr {};
}  // namespace ie
struct packet : med::sequence<
    med::mandatory<ie::hardware_type>,
    med::mandatory<ie::protocol_type>,
    med::mandatory<ie::hardware_size>,
    med::mandatory<ie::protocol_size>,
    med::mandatory<ie::opcode>,
    med::mandatory<ie::sender_mac>,
    med::mandatory<ie::sender_ip>,
    med::mandatory<ie::target_mac>,
    med::mandatory<ie::target_ip>>
{};
}  // namespace arp

namespace ipv4 {
namespace ie {
struct version_and_ihl : med::value<uint8_t> {
    uint8_t version() const {
        return get() >> 4;
    }
    uint8_t ihl() const {
        return get() & 0x0F;
    }
    void setVersionAndIhl(uint8_t version, uint8_t ihl) {
        set((version << 4) | (ihl & 0x0F));
    }
};
struct dscp_and_ecn   : med::value<uint8_t> {};
struct total_length   : med::value<uint16_t> {};
struct identification : med::value<uint16_t> {};

struct flags_and_fragment : med::value<uint16_t> {
    uint8_t flags() const {
        return get() >> 13;
    }
    uint16_t fragmentOffset() const {
        return get() & 0x1FFF;
    }
};

struct ttl             : med::value<uint8_t> {};
struct protocol        : med::value<uint8_t> {};
struct header_checksum : med::value<uint16_t> {};
struct src_ip          : med::value<uint32_t> {};
struct dst_ip          : med::value<uint32_t> {};
} // namespace ie

struct packet : med::sequence<
    med::mandatory<ie::version_and_ihl>,
    med::mandatory<ie::dscp_and_ecn>,
    med::mandatory<ie::total_length>,
    med::mandatory<ie::identification>,
    med::mandatory<ie::flags_and_fragment>,
    med::mandatory<ie::ttl>,
    med::mandatory<ie::protocol>,
    med::mandatory<ie::header_checksum>,
    med::mandatory<ie::src_ip>,
    med::mandatory<ie::dst_ip>>
{};
}  // namespace ipv4
}  // namespace protocol

#endif
