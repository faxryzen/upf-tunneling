#define BOOST_TEST_MODULE types
#include <boost/test/included/unit_test.hpp>

#include "types.hpp"

#include <med/med.hpp>
#include <med/decoder_context.hpp>
#include <med/encoder_context.hpp>
#include <med/octet_decoder.hpp>
#include <med/octet_encoder.hpp>
#include <med/sequence.hpp>
#include <med/octet_string.hpp>

namespace test
{

BOOST_AUTO_TEST_CASE(ip_parsing)
{
    sav::ip ip;
    ip.setip(192, 168, 0, 7);
    BOOST_TEST(ip.print() == "192.168.0.7");
}

BOOST_AUTO_TEST_CASE(ip_scope)
{
    sav::ip ip;
    {
        const uint8_t raw[4] = {192, 123, 0, 2};
        med::decoder_context<> ctx;
        ctx.reset(raw, 4);

        decode(med::octet_decoder{ctx}, ip);

        BOOST_TEST(ip.print() == "192.123.0.2");
    }
    BOOST_TEST(ip.print() == "192.123.0.2");
}

struct TestIP : med::sequence<med::mandatory<sav::ip>>{};

BOOST_AUTO_TEST_CASE(ip_decode)
{
    uint8_t raw[4] = {0xC0, 0xA8, 0x07, 0x01};
    med::decoder_context<> ctx;
    ctx.reset(raw, 4);

    TestIP msg;
    decode(med::octet_decoder{ctx}, msg);

    auto ip = msg.get<sav::ip>().asArray();
    BOOST_TEST(ip[0] == 0xC0);
    BOOST_TEST(ip[1] == 0xA8);
    BOOST_TEST(ip[2] == 0x07);
    BOOST_TEST(ip[3] == 0x01);
}

BOOST_AUTO_TEST_CASE(ip_encode)
{
    uint8_t raw[4] = {};
    med::encoder_context<> ctx{raw};

    TestIP msg;
    msg.ref<sav::ip>().setip(192, 168, 0, 7);

    encode(med::octet_encoder{ctx}, msg);
    BOOST_TEST(raw[0] == 192);
    BOOST_TEST(raw[1] == 168);
    BOOST_TEST(raw[2] == 0);
    BOOST_TEST(raw[3] == 7);
}

BOOST_AUTO_TEST_CASE(mac_parsing)
{
    sav::MAC mac;
    mac.setMAC(0x00, 0x1A, 0x2B, 0x3C, 0x4D, 0x5E);
    BOOST_TEST(mac.print() == "00:1a:2b:3c:4d:5e");

    auto data = mac.asArray();
    BOOST_TEST(data[0] == 0x00);
    BOOST_TEST(data[1] == 0x1A);
    BOOST_TEST(data[2] == 0x2B);
    BOOST_TEST(data[3] == 0x3C);
    BOOST_TEST(data[4] == 0x4D);
    BOOST_TEST(data[5] == 0x5E);
}

} // namespace test

