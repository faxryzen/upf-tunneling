#ifndef IP_ADDR
#define IP_ADDR

#include <iostream>
#include <iomanip>
#include <cstdint>

namespace sav
{

struct ip
{
    uint8_t addr[4];
};

std::ostream& operator<<(std::ostream& out, const ip& ip)
{
    out << ip.addr[0];
    for (int i = 1; i < 4; ++i)
    {
        out << "." << ip.addr[i];
    }
    return out;
}

} // namespace sav

#endif
