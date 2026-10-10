#ifndef IP_ADDR_HPP
#define IP_ADDR_HPP

#include <iostream>
#include <format>
#include <cstdint>

namespace sav
{

struct ip
{
    uint8_t addr[4];

    bool operator==(const ip& o) const
    {
        return std::memcmp(addr, o.addr, 4) == 0;
    }
    std::string toString() const
    {
        return std::format("{}.{}.{}.{}", addr[0], addr[1], addr[2], addr[3]);
    }
};
} // namespace sav

#endif
