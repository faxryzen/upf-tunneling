#ifndef UE_HPP
#define UE_HPP

#include "ip_addr.hpp"

namespace sav
{
struct ue_t
{
    ip addr;
    size_t teid_dl;
    size_t teid_ul;
};
} // namespace sav

#endif
