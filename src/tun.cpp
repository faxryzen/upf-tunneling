#include "types.hpp"
#include "ue.hpp"

#include <iostream>
#include <iomanip>
#include <cstring>
#include <span>
#include <unordered_map>

#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <linux/if_ether.h>
#include <linux/if_packet.h>
#include <net/if.h>

#include <boost/asio.hpp>
#include <med/decoder_context.hpp>
#include <med/encoder_context.hpp>
#include <med/octet_decoder.hpp>
#include <med/octet_encoder.hpp>

template <typename CompletionToken>
auto async_recvmsg()

int main()
{
    using namespace boost::asio::ip;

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

    auto ueSubnet = make_network_v4("192.168.7.0/24");

    // sav::ue_t ue1{.addr = {192, 168, 7, 1}, .teid_dl = 2, .teid_ul = 3};
    // sav::ue_t ue2{.addr = {192, 168, 7, 2}, .teid_dl = 4, .teid_ul = 5};
    // sav::ue_t ue3{.addr = {192, 168, 7, 3}, .teid_dl = 6, .teid_ul = 7};
    // sav::ue_t ue4{.addr = {192, 168, 7, 4}, .teid_dl = 8, .teid_ul = 9};

    // std::unordered_map<address_v4, sav::ue_t&> ueContext{
    //     {make_address_v4(ue1.addr.toString()), ue1},
    //     {make_address_v4(ue2.addr.toString()), ue2},
    //     {make_address_v4(ue3.addr.toString()), ue3},
    //     {make_address_v4(ue4.addr.toString()), ue4},
    // };

    std::cout << "Socket listens\n";

    // auto ctx = boost::asio::io_context{1};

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
        med::decoder_context<> ctx;
        ctx.reset(buffer, 2048);

        sav::EthernetFrame frame;
        decode(med::octet_decoder(ctx), frame);

        if (!frame.is_set())
        {
            std::cout << "Received packet dropped: error parsing ethernet frame\n";
            continue;
        }
        if (auto const* req = frame.get<sav::L3Payload>().get<sav::ARP>())
        {
            if (req->get<sav::opcode>().get_encoded() != 1)
            {
                std::cout << "Received packet dropped: error parsing ARP-request\n";
                continue;
            }
            std::string targetStr = req->get<sav::trgIP>().print();
            if (!make_network_v4(make_address_v4(targetStr), 32).is_subnet_of(ueSubnet))
            {
                std::cout << "Received packet dropped: unsupported UE ip\n";
                continue;
            }
            std::cout << "Received packet successfully gotten\n";
        }
        else
        {
            std::cout << "Received packet dropped: unsupported packet type\n";
            continue;
        }
    }

    return 0;
}
