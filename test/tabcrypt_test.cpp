#include <tabcrypt.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/benchmark/catch_benchmark.hpp>

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

namespace {
    std::vector<unsigned char> makeCiphertext(const std::vector<unsigned char> &secret, const std::vector<unsigned char> &message) {
        std::vector<unsigned char> ciphertext(message.size() + tabcrypt::OVERHEAD);
        REQUIRE(tabcrypt::encrypt(secret, message, ciphertext) == tabcrypt::Error::None);
        return ciphertext;
    }
}

TEST_CASE("round trip works for many message lengths", "[tabcrypt]") {
    const std::vector<unsigned char> secret(tabcrypt::KEY_SIZE, 't');

    for (std::size_t size : {1024, 5 * 1024, 10 * 1024, 100 * 1024, 1024 * 1024}) {
        std::vector<unsigned char> message(size);
        for (std::size_t i = 0; i < size; ++i) {
            message[i] = static_cast<unsigned char>(i);
        }

        const std::vector<unsigned char> ciphertext = makeCiphertext(secret, message);
        std::vector<unsigned char> decryptedMessage(size);
        REQUIRE(tabcrypt::decrypt(secret, ciphertext, decryptedMessage) == tabcrypt::Error::None);
        CHECK(decryptedMessage == message);
    }
}

TEST_CASE("encrypt output is nonce, ciphertext and tag", "[tabcrypt]") {
    const std::vector<unsigned char> secret(tabcrypt::KEY_SIZE, 't');
    const std::vector<unsigned char> message = {'H', 'E', 'L', 'L', 'O'};

    const std::vector<unsigned char> first = makeCiphertext(secret, message);
    const std::vector<unsigned char> second = makeCiphertext(secret, message);

    CHECK(first.size() == message.size() + tabcrypt::OVERHEAD);
    CHECK(!std::equal(message.begin(), message.end(), first.begin() + tabcrypt::NONCE_SIZE));
    CHECK(first != second);
}

TEST_CASE("encrypt writes into a larger buffer without touching the excess", "[tabcrypt]") {
    const std::vector<unsigned char> secret(tabcrypt::KEY_SIZE, 't');
    const std::vector<unsigned char> message = {'H', 'E', 'L', 'L', 'O'};

    std::vector<unsigned char> ciphertext(message.size() + tabcrypt::OVERHEAD + 8, 0xAA);
    REQUIRE(tabcrypt::encrypt(secret, message, ciphertext) == tabcrypt::Error::None);

    CHECK(std::all_of(ciphertext.end() - 8, ciphertext.end(), [](unsigned char b) { return b == 0xAA; }));
}

TEST_CASE("decrypt rejects tampered ciphertext", "[tabcrypt]") {
    const std::vector<unsigned char> secret(tabcrypt::KEY_SIZE, 't');
    const std::vector<unsigned char> message = {'H', 'E', 'L', 'L', 'O'};
    const std::vector<unsigned char> original = makeCiphertext(secret, message);
    std::vector<unsigned char> out(message.size());

    SECTION("flipped nonce") {
        std::vector<unsigned char> ciphertext = original;
        ciphertext[0] ^= 0x01;
        CHECK(tabcrypt::decrypt(secret, ciphertext, out) == tabcrypt::Error::AuthenticationFailed);
    }

    SECTION("flipped ciphertext") {
        std::vector<unsigned char> ciphertext = original;
        ciphertext[tabcrypt::NONCE_SIZE] ^= 0x01;
        CHECK(tabcrypt::decrypt(secret, ciphertext, out) == tabcrypt::Error::AuthenticationFailed);
    }

    SECTION("flipped tag") {
        std::vector<unsigned char> ciphertext = original;
        ciphertext.back() ^= 0x01;
        CHECK(tabcrypt::decrypt(secret, ciphertext, out) == tabcrypt::Error::AuthenticationFailed);
    }

    SECTION("truncated tag") {
        std::vector<unsigned char> ciphertext = original;
        ciphertext.pop_back();
        CHECK(tabcrypt::decrypt(secret, ciphertext, out) == tabcrypt::Error::AuthenticationFailed);
    }
}

TEST_CASE("decrypt rejects wrong key", "[tabcrypt]") {
    const std::vector<unsigned char> secret(tabcrypt::KEY_SIZE, 't');
    const std::vector<unsigned char> wrongSecret(tabcrypt::KEY_SIZE, 'u');
    const std::vector<unsigned char> message = {'H', 'E', 'L', 'L', 'O'};
    const std::vector<unsigned char> ciphertext = makeCiphertext(secret, message);

    std::vector<unsigned char> out(message.size());
    CHECK(tabcrypt::decrypt(wrongSecret, ciphertext, out) == tabcrypt::Error::AuthenticationFailed);
}

// tabcrypt-test "[benchmark]"
TEST_CASE("encrypt and decrypt benchmark", "[tabcrypt][.benchmark]") {
    const std::vector<unsigned char> secret(tabcrypt::KEY_SIZE, 't');

    for (std::size_t size : {1024, 5 * 1024, 10 * 1024, 100 * 1024, 1024 * 1024}) {
        std::vector<unsigned char> payload(size);
        std::generate(payload.begin(), payload.end(), std::rand);

        std::vector<unsigned char> payloadCiphertext(payload.size() + tabcrypt::OVERHEAD);
        std::vector<unsigned char> decryptedPayload(payload.size());

        BENCHMARK("roundtrip " + std::to_string(size) + " bytes") {
            tabcrypt::encrypt(secret, payload, payloadCiphertext);
            return tabcrypt::decrypt(secret, payloadCiphertext, decryptedPayload);
        };
    }
}

TEST_CASE("encrypt rejects invalid input", "[tabcrypt]") {
    const std::vector<unsigned char> secret(tabcrypt::KEY_SIZE, 't');
    const std::vector<unsigned char> message = {'H', 'E', 'L', 'L', 'O'};
    std::vector<unsigned char> ciphertext(message.size() + tabcrypt::OVERHEAD);

    SECTION("invalid key size") {
        const std::vector<unsigned char> shortSecret(tabcrypt::KEY_SIZE - 1, 't');
        CHECK(tabcrypt::encrypt(shortSecret, message, ciphertext) == tabcrypt::Error::InvalidKeySize);
    }

    SECTION("buffer too small") {
        std::vector<unsigned char> smallBuffer(ciphertext.size() - 1);
        CHECK(tabcrypt::encrypt(secret, message, smallBuffer) == tabcrypt::Error::BufferTooSmall);
    }
}

TEST_CASE("decrypt rejects invalid input", "[tabcrypt]") {
    const std::vector<unsigned char> secret(tabcrypt::KEY_SIZE, 't');
    const std::vector<unsigned char> ciphertext(5 + tabcrypt::OVERHEAD);
    std::vector<unsigned char> out(ciphertext.size() - tabcrypt::OVERHEAD);

    SECTION("invalid key size") {
        const std::vector<unsigned char> shortSecret(tabcrypt::KEY_SIZE - 1, 't');
        CHECK(tabcrypt::decrypt(shortSecret, ciphertext, out) == tabcrypt::Error::InvalidKeySize);
    }

    SECTION("ciphertext too short") {
        const std::vector<unsigned char> shortCiphertext(tabcrypt::OVERHEAD - 1);
        CHECK(tabcrypt::decrypt(secret, shortCiphertext, out) == tabcrypt::Error::InvalidCiphertext);
    }

    SECTION("buffer too small") {
        std::vector<unsigned char> smallBuffer(out.size() - 1);
        CHECK(tabcrypt::decrypt(secret, ciphertext, smallBuffer) == tabcrypt::Error::BufferTooSmall);
    }
}
