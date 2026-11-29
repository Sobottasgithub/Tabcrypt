#include "../include/tabcrypt.h"

#include <sodium.h>
#include <sodium/crypto_aead_chacha20poly1305.h>

#ifndef TABCRYPT_SODIUM_INIT
#define TABCRYPT_SODIUM_INIT            \
    if (sodium_init() < 0) {            \
        return Error::SodiumInitFailed; \
    }
#endif

namespace tabcrypt {

    Error encrypt(std::span<const unsigned char> secret, std::span<const unsigned char> plaintext, std::span<unsigned char> out) {

        TABCRYPT_SODIUM_INIT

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

        TABCRYPT_SODIUM_INIT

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
            return Error::AuthenticationFailed;
        }

        return Error::None;
    }
}
