#ifndef ETHERNET_FRAME
#define ETHERNET_FRAME

#include "mac_addr.hpp"

#include <iostream>
#include <cstring>
#include <optional>
#include <span>

#include <netinet/in.h>

namespace sav
{
struct EthernetHeader
{
    MAC      dst;
    MAC      src;
    uint16_t type;
};

class EthernetFrame
{
    std::optional<EthernetHeader> header;
    std::span<const uint8_t>      payload;

public:
    static std::optional<EthernetFrame> parse(std::span<const uint8_t> data)
    {
        if (data.size() < 14)
        {
            return std::nullopt;
        }
        EthernetFrame frame;
        if (!frame.header) { frame.header.emplace(); }
        std::memcpy(std::addressof(frame.header->dst), data.data(), 6);
        std::memcpy(std::addressof(frame.header->src), data.data() + 6, 6);
        std::memcpy(std::addressof(frame.header->type), data.data() + 12, 2);
        frame.header->type = ntohs(frame.header->type);

        frame.payload = data.subspan(14);
        return frame;
    }

    void log()
    {
        std::cout << "Received message from " << header->src << " to " << header->dst << "\n";
    }
    EthernetHeader& refHeader() { return header.value(); }
    std::optional<EthernetHeader> getHeader() noexcept { return header; }
    std::span<const uint8_t> getPayload() { return payload; }
};
} // namespace sav

#endif
