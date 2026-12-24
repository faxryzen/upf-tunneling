#include "types.hpp"
#include "ue.hpp"

#include <iostream>
#include <iomanip>
#include <span>
#include <unordered_map>

#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <linux/if_ether.h>
#include <linux/if_packet.h>
#include <net/if.h>

#include <boost/asio.hpp>
#include <boost/scope_exit.hpp>

#include <med/decoder_context.hpp>
#include <med/encoder_context.hpp>
#include <med/octet_decoder.hpp>
#include <med/octet_encoder.hpp>

using namespace boost;

class Connection: public std::enable_shared_from_this<Connection>
{
public:
    Connection(asio::io_context& ctx, const std::string& ifaceName):
        socket_(ctx),
        ifaceName_(ifaceName)
    {
        int fd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
        if (fd < 0) { throw std::runtime_error("cant create socket"); }
        bool success = false;
        BOOST_SCOPE_EXIT(&success, &fd) { if (!success) { close(fd); }; } BOOST_SCOPE_EXIT_END

        sockaddr_ll sll{};
        sll.sll_family = AF_PACKET;
        sll.sll_protocol = htons(ETH_P_ALL);
        sll.sll_ifindex = static_cast<int>(if_nametoindex(ifaceName_.c_str()));
        if (!sll.sll_ifindex) { throw std::runtime_error("cant find interface " + ifaceName_); }
        if (bind(fd, reinterpret_cast<sockaddr*>(&sll), sizeof(sll)) < 0) { throw std::runtime_error("cant bind socket"); }

        socklen_t len = sizeof(sll);
        if (getsockname(fd, reinterpret_cast<sockaddr*>(&sll), &len) < 0) { throw std::runtime_error("cant getsockname"); }

        macAddress_.setMAC(sll.sll_addr[0], sll.sll_addr[1], sll.sll_addr[2],
                           sll.sll_addr[3], sll.sll_addr[4], sll.sll_addr[5]);

        int flags = fcntl(fd, F_GETFL, 0);
        if (flags < 0) { throw std::runtime_error("cant get flags for socket"); }
        if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) { throw std::runtime_error("cant set flags for socket"); }
        socket_.assign(asio::generic::raw_protocol(AF_PACKET, htons(ETH_P_ALL)), fd);
        success = true;
        std::cerr << "Socket created\n";
    }

    asio::awaitable<void> receiveLoop() {
        auto self = shared_from_this();
        auto executor = co_await asio::this_coro::executor;

        std::array<uint8_t, 4096> buffer;
        while (true) {
            auto [ec, extracted] = co_await socket_.async_receive(
                asio::buffer(buffer),
                asio::as_tuple(asio::use_awaitable)
            );
            if (ec) { break; }
            std::cerr << "Packet Received\n";

            std::vector<std::uint8_t> rawPacket(buffer.begin(), buffer.begin() + extracted);
            decodeEthernetAndDispatch(std::move(rawPacket), executor);
        }
        co_return;
    }

    void decodeEthernetAndDispatch(std::vector<std::uint8_t> data, asio::any_io_executor& executor) {
        med::decoder_context<> decCtx;
        decCtx.reset(data.data(), 4096);

        protocol::ethernet::frame frame;
        decode(med::octet_decoder(decCtx), frame);

        if (!frame.is_set()) {
            std::cerr << "Received packet dropped: error parsing ethernet frame\n";
            return;
        }
        if (auto const* req = frame.get<protocol::ethernet::ie::payload>().get<protocol::arp::packet>()) {
            if (req->get<protocol::arp::ie::opcode>().get_encoded() != 1) { // opcode cringe
                std::cerr << "Received packet dropped: error parsing ARP-request\n";
                return;
            }
            std::string targetStr = req->get<protocol::arp::ie::target_ip>().print();
            std::cout << "Someone is asking about " << targetStr << "\n";
            asio::co_spawn(executor, handlePacket(*req), asio::detached);
        } else {
            std::cerr << "Received packet dropped: unsupported packet type\n";
            return;
        }
    }

    asio::awaitable<void> handlePacket(protocol::arp::packet packet) {
        uint8_t buffer[4096];
        med::encoder_context<> encCtx{buffer, sizeof(buffer)};
        med::octet_encoder encoder{encCtx};

        protocol::arp::packet arpReply{packet};
        arpReply.ref<protocol::arp::ie::opcode>().set(2);
        arpReply.ref<protocol::arp::ie::sender_mac>().set(macAddress_.get());
        arpReply.ref<protocol::arp::ie::sender_ip>().set(packet.get<protocol::arp::ie::target_ip>().get());
        arpReply.ref<protocol::arp::ie::target_mac>().set(packet.get<protocol::arp::ie::sender_mac>().get());
        arpReply.ref<protocol::arp::ie::target_ip>().set(packet.get<protocol::arp::ie::sender_ip>().get());

        protocol::ethernet::frame frame;
        frame.ref<protocol::ethernet::ie::dst_mac>().set(packet.get<protocol::arp::ie::sender_mac>().get());
        frame.ref<protocol::ethernet::ie::src_mac>().set(macAddress_.get());
        frame.ref<protocol::ethernet::ie::payload>().ref<protocol::arp::packet>() = arpReply;

        encode(encoder, frame);
        auto size = encCtx.buffer().get_offset();

        /*auto sent = */co_await socket_.async_send(
            asio::buffer(buffer, size),
            asio::use_awaitable
        );

        co_return;
    }
private:
    asio::generic::raw_protocol::socket socket_;
    std::string ifaceName_;
    protocol::mac_addr macAddress_{};

    // std::unordered_map<protocol::IPv4, sav::ue_t&> ueContext{
    //     {make_address_v4(ue1.addr.toString()), ue1},
    //     {make_address_v4(ue2.addr.toString()), ue2},
    //     {make_address_v4(ue3.addr.toString()), ue3},
    //     {make_address_v4(ue4.addr.toString()), ue4},
    // };
};

int main()
{
    asio::io_context ctx{1};
    auto connection = std::make_shared<Connection>(ctx, "upf_cn_veth");
    asio::co_spawn(ctx, connection->receiveLoop(), asio::detached);
    ctx.run();
}

    // auto ueSubnet = make_network_v4("192.168.7.0/24");

    // // sav::ue_t ue1{.addr = {192, 168, 7, 1}, .teid_dl = 2, .teid_ul = 3};
    // // sav::ue_t ue2{.addr = {192, 168, 7, 2}, .teid_dl = 4, .teid_ul = 5};
    // // sav::ue_t ue3{.addr = {192, 168, 7, 3}, .teid_dl = 6, .teid_ul = 7};
    // // sav::ue_t ue4{.addr = {192, 168, 7, 4}, .teid_dl = 8, .teid_ul = 9};

    // // std::unordered_map<address_v4, sav::ue_t&> ueContext{
    // //     {make_address_v4(ue1.addr.toString()), ue1},
    // //     {make_address_v4(ue2.addr.toString()), ue2},
    // //     {make_address_v4(ue3.addr.toString()), ue3},
    // //     {make_address_v4(ue4.addr.toString()), ue4},
    // // };
