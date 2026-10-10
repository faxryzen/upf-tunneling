#ifndef MAC_ADDR_HPP
#define MAC_ADDR_HPP

#include <iostream>
#include <iomanip>
#include <cstdint>

namespace sav
{
struct MAC
{
    uint8_t addr[6];
};

std::ostream& operator<<(std::ostream& out, const MAC& mac)
{
    out << std::hex << std::setfill('0');
    out << std::setw(2) << static_cast<int>(mac.addr[0]);
    for (int i = 1; i < 6; ++i)
    {
        out << ":" << std::setw(2) << static_cast<int>(mac.addr[i]);
    }
    out << std::dec;
    return out;
}
} // namespace sav

#endif
