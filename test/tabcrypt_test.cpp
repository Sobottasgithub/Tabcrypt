#include <tabcrypt.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/benchmark/catch_benchmark.hpp>

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

TEST_CASE("encrypt and decrypt round trip", "[tabcrypt]") {
    const std::vector<unsigned char> secret(tabcrypt::KEY_SIZE, 't');
    const std::vector<unsigned char> message = {'H', 'E', 'L', 'L', 'O'};

    std::vector<unsigned char> packet(message.size() + tabcrypt::OVERHEAD);
    REQUIRE(tabcrypt::encrypt(secret, message, packet) == tabcrypt::Error::None);

    std::vector<unsigned char> decryptedMessage(packet.size() - tabcrypt::OVERHEAD);
    REQUIRE(tabcrypt::decrypt(secret, packet, decryptedMessage) == tabcrypt::Error::None);
    CHECK(decryptedMessage == message);
}

// tabcrypt-test "[benchmark]"
TEST_CASE("encrypt and decrypt benchmark", "[tabcrypt][.benchmark]") {
    const std::vector<unsigned char> secret(tabcrypt::KEY_SIZE, 't');

    for (std::size_t size : {1024, 5 * 1024, 10 * 1024, 100 * 1024, 1024 * 1024}) {
        std::vector<unsigned char> payload(size);
        std::generate(payload.begin(), payload.end(), std::rand);

        std::vector<unsigned char> payloadPacket(payload.size() + tabcrypt::OVERHEAD);
        std::vector<unsigned char> decryptedPayload(payload.size());

        BENCHMARK("roundtrip " + std::to_string(size) + " bytes") {
            tabcrypt::encrypt(secret, payload, payloadPacket);
            return tabcrypt::decrypt(secret, payloadPacket, decryptedPayload);
        };
    }
}

TEST_CASE("encrypt rejects invalid input", "[tabcrypt]") {
    const std::vector<unsigned char> secret(tabcrypt::KEY_SIZE, 't');
    const std::vector<unsigned char> message = {'H', 'E', 'L', 'L', 'O'};
    std::vector<unsigned char> packet(message.size() + tabcrypt::OVERHEAD);

    SECTION("invalid key size") {
        const std::vector<unsigned char> shortSecret(tabcrypt::KEY_SIZE - 1, 't');
        CHECK(tabcrypt::encrypt(shortSecret, message, packet) == tabcrypt::Error::InvalidKeySize);
    }

    SECTION("buffer too small") {
        std::vector<unsigned char> smallBuffer(packet.size() - 1);
        CHECK(tabcrypt::encrypt(secret, message, smallBuffer) == tabcrypt::Error::BufferTooSmall);
    }
}

TEST_CASE("decrypt rejects invalid input", "[tabcrypt]") {
    const std::vector<unsigned char> secret(tabcrypt::KEY_SIZE, 't');
    const std::vector<unsigned char> packet(5 + tabcrypt::OVERHEAD);
    std::vector<unsigned char> out(packet.size() - tabcrypt::OVERHEAD);

    SECTION("invalid key size") {
        const std::vector<unsigned char> shortSecret(tabcrypt::KEY_SIZE - 1, 't');
        CHECK(tabcrypt::decrypt(shortSecret, packet, out) == tabcrypt::Error::InvalidKeySize);
    }

    SECTION("packet too short") {
        const std::vector<unsigned char> shortPacket(tabcrypt::OVERHEAD - 1);
        CHECK(tabcrypt::decrypt(secret, shortPacket, out) == tabcrypt::Error::InvalidCyphertext);
    }

    SECTION("buffer too small") {
        std::vector<unsigned char> smallBuffer(out.size() - 1);
        CHECK(tabcrypt::decrypt(secret, packet, smallBuffer) == tabcrypt::Error::BufferTooSmall);
    }
}
