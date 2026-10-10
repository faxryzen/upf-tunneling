#ifndef ETHERNET_FRAME_HPP
#define ETHERNET_FRAME_HPP

#include "mac_addr.hpp"

#include <iostream>
#include <cstring>
#include <optional>
#include <span>

#include <netinet/in.h>

namespace sav
{
struct ethernet_header_t
{
    MAC      dst;
    MAC      src;
    uint16_t type;
};

struct ethernet_frame_t
{
    ethernet_header_t        header;
    std::span<const uint8_t> payload;

    static std::optional<ethernet_frame_t> decode(std::span<const uint8_t> data)
    {
        if (data.size() < 14)
        {
            return std::nullopt;
        }
        ethernet_frame_t frame;
        std::memcpy(std::addressof(frame.header.dst), data.data(), 6);
        std::memcpy(std::addressof(frame.header.src), data.data() + 6, 6);
        std::memcpy(std::addressof(frame.header.type), data.data() + 12, 2);
        frame.header.type = ntohs(frame.header.type);

        frame.payload = data.subspan(14);
        return frame;
    }
};
} // namespace sav

#endif
