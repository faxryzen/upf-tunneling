#include "ethernet_frame.hpp"
#include "packet_ARP.hpp"

#include <iostream>
#include <iomanip>
#include <cstring>
#include <span>

#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <linux/if_ether.h>
#include <linux/if_packet.h>
#include <net/if.h>


int main()
{
    int dnSocket = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
    sockaddr_ll sll{};
    sll.sll_family   = AF_PACKET;
    sll.sll_protocol = htons(ETH_P_ALL);
    sll.sll_ifindex  = static_cast<int>(if_nametoindex("upf_cn_veth"));
    int dnBind = bind(dnSocket, (sockaddr*)&sll, sizeof(sll));
    if (dnBind == -1)
    {
        std::cerr << strerror(errno) << "\n";
        return 1;
    }

    while (true)
    {
        uint8_t buffer[2048] = {};
        iovec iov{buffer, sizeof(buffer)};

        msghdr msg{};
        msg.msg_name = std::addressof(sll);
        msg.msg_namelen = sizeof(sll);
        msg.msg_iov = std::addressof(iov);
        msg.msg_iovlen = 1;

        size_t readed = recvmsg(dnSocket, std::addressof(msg), 0);

        auto fr = sav::EthernetFrame::parse(buffer);
        if (!fr)
        {
            continue;
        }
        if (fr->refHeader().type == ETH_P_ARP)
        {
            auto packet = sav::PacketARP::parse(fr->getPayload());
        }


    }

    return 0;
}
