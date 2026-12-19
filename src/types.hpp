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


struct MAC: med::value<med::bytes<6>>
{
    std::string print() const
    {
        uint64_t v = this->get();
        std::ostringstream out;
        out << std::hex << std::setw(2) << std::setfill('0') << int((v >> ((5) * 8)) & 0xFF);
        for (int i = 1; i < 6; ++i)
        {
            uint8_t b = (v >> ((5 - i) * 8)) & 0xFF;
            out << ':' << std::hex << std::setw(2) << std::setfill('0') << int(b);
        }
        return out.str();
    }

    void setMAC(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e, uint8_t f)
    {
        uint64_t v = (uint64_t(a) << 40) | (uint64_t(b) << 32) | (uint64_t(c) << 24)
                   | (uint64_t(d) << 16) | (uint64_t(e) <<  8) |  uint64_t(f);
        this->set(v); // i hate c++
    }

    std::array<uint8_t, 6> asArray() const
    {
        uint64_t v = this->get();
        return
        {
            uint8_t(v >> 40), uint8_t(v >> 32), uint8_t(v >> 24),
            uint8_t(v >> 16), uint8_t(v >>  8), uint8_t(v)
        };
    }
};

struct ip: med::value<med::bytes<4>>
{
    std::string print() const
    {
        uint32_t d = this->get();
        return std::format("{}.{}.{}.{}", (d >> 24) & 0xFF,(d >> 16) & 0xFF,(d >> 8) & 0xFF, d & 0xFF);
    }

    void setip(uint8_t a, uint8_t b, uint8_t c, uint8_t d)
    {
        uint32_t v = (uint32_t(a) << 24) | (uint32_t(b) << 16) | (uint32_t(c) <<  8) |  uint32_t(d);
        this->set(v);
    }

    std::array<uint8_t, 4> asArray() const
    {
        uint32_t v = this->get();
        return {uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >>  8), uint8_t(v)};
    }

    bool inSubnet(uint8_t a, uint8_t b, uint8_t c) const
    {
        uint32_t v = this->get();
        return uint8_t(v >> 24) == a && uint8_t(v >> 16) == b && uint8_t(v >>  8) == c;
    }
};
/*
    ==== ARP Packet ====
*/
struct DstMac: MAC {};
struct SrcMac: MAC {};
struct EtherType: med::value<uint16_t> {};

struct hardType: med::value<uint16_t> {};
struct protType: med::value<uint16_t> {};
struct hardSize: med::value<uint8_t> {};
struct protSize: med::value<uint8_t> {};
struct opcode:   med::value<uint16_t> {};
struct sendMAC: MAC {};
struct trgMAC:  MAC {};
struct sendIP:  ip {};
struct trgIP:   ip {};
namespace protocol {
struct ARP: med::sequence<
    med::mandatory<hardType>,
    med::mandatory<protType>,
    med::mandatory<hardSize>,
    med::mandatory<protSize>,
    med::mandatory<opcode>,
    med::mandatory<sendMAC>,
    med::mandatory<sendIP>,
    med::mandatory<trgMAC>,
    med::mandatory<trgIP>>
{};
/*
    ==== IPv4 Packet ====
*/
struct IPv4: med::sequence<
    med::mandatory<hardType>,
    med::mandatory<protType>>
{};
/*
    ==== Ethernet Frame ====
*/
struct Unsupported : med::octet_string<> {};
struct any_tag : med::value<uint16_t>
{
    static constexpr char const* name() { return "Any"; }
    static constexpr bool match(value_type) { return true; }
};

template <uint16_t TAG>
using T = med::value<med::fixed<TAG, uint16_t>>;
struct L3_Payload: med::choice<
    med::mandatory<T<ETH_P_ARP>, ARP>,
    med::mandatory<T<ETH_P_IP>, IPv4>,
    med::mandatory<any_tag, Unsupported>>
{};

struct Ethernet: med::sequence<
    med::mandatory<DstMac>,
    med::mandatory<SrcMac>,
    med::mandatory<L3_Payload>>
{};
}  // namespace protocol

#endif
