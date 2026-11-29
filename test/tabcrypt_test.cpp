#include <tabcrypt.h>

#include <catch2/catch_test_macros.hpp>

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
        CHECK(tabcrypt::decrypt(secret, shortPacket, out) == tabcrypt::Error::InvalidPacket);
    }

    SECTION("buffer too small") {
        std::vector<unsigned char> smallBuffer(out.size() - 1);
        CHECK(tabcrypt::decrypt(secret, packet, smallBuffer) == tabcrypt::Error::BufferTooSmall);
    }
}
