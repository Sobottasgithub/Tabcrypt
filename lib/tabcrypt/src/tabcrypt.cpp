#include "../include/tabcrypt.h"

#include <sodium.h>
#include <sodium/crypto_aead_chacha20poly1305.h>
#include <tablog.h>

#include <string>

#ifdef TABCRYPT_VERBOSE
#define TABCRYPT_LOG(message) internal::logger().log(tablog::INFO, message)
#else
#define TABCRYPT_LOG(message) ((void)0)
#endif

#define TABCRYPT_SODIUM_CHECK           \
    if (internal::sodiumInitResult < 0) {         \
        return Error::SodiumInitFailed; \
    }

namespace tabcrypt {

    namespace internal {

        tablog::Tablog &logger() {
            static tablog::Tablog instance = [] {
                tablog::Tablog tablog;
                tablog.configure("tabcrypt");
                return tablog;
            }();
            return instance;
        }

        int sodiumInitResult = -1;

        __attribute__((constructor)) void initSodium() {
            sodiumInitResult = sodium_init();
            if (sodiumInitResult < 0) {
                logger().log(tablog::ERROR, "sodium_init failed with code " + std::to_string(sodiumInitResult));
            }
        }

    }

    Error encrypt(std::span<const unsigned char> secret, std::span<const unsigned char> plaintext, std::span<unsigned char> out) {

        TABCRYPT_SODIUM_CHECK

        TABCRYPT_LOG("encrypt: " + std::to_string(plaintext.size()) + " plaintext bytes");

        if (secret.size() != KEY_SIZE) {
            return Error::InvalidKeySize;
        }
        if (out.size() < plaintext.size() + OVERHEAD) {
            return Error::BufferTooSmall;
        }

        randombytes_buf(out.data(), NONCE_SIZE);

        unsigned long long ciphertext_size;

        crypto_aead_xchacha20poly1305_ietf_encrypt(
            out.data() + NONCE_SIZE, &ciphertext_size,
            plaintext.data(), plaintext.size(),
            nullptr, 0,
            nullptr,
            out.data(), secret.data());

        return Error::None;
    }

    Error decrypt(std::span<const unsigned char> secret, std::span<const unsigned char> cyphertext, std::span<unsigned char> out) {

        TABCRYPT_SODIUM_CHECK

        TABCRYPT_LOG("decrypt: " + std::to_string(cyphertext.size()) + " cyphertext bytes");

        if (secret.size() != KEY_SIZE) {
            return Error::InvalidKeySize;
        }
        if (cyphertext.size() < OVERHEAD) {
            return Error::InvalidCyphertext;
        }

        const std::size_t size = cyphertext.size() - OVERHEAD;
        if (out.size() < size) {
            return Error::BufferTooSmall;
        }

        unsigned long long plaintext_size;

        if (crypto_aead_xchacha20poly1305_ietf_decrypt(
                out.data(), &plaintext_size,
                nullptr,
                cyphertext.data() + NONCE_SIZE, cyphertext.size() - NONCE_SIZE,
                nullptr, 0,
                cyphertext.data(), secret.data()) != 0) {
            TABCRYPT_LOG("decrypt: authentication failed");
            return Error::AuthenticationFailed;
        }

        return Error::None;
    }
}
