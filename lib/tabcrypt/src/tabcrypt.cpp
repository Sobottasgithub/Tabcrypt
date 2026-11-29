#include "../include/tabcrypt.h"

#include <algorithm>
#include <sodium.h>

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

        std::fill_n(out.begin(), NONCE_SIZE, 0);
        std::copy(plaintext.begin(), plaintext.end(), out.begin() + NONCE_SIZE);
        std::fill_n(out.begin() + NONCE_SIZE + plaintext.size(), CHECKSUM_SIZE, 0);

        return Error::None;
    }

    Error decrypt(std::span<const unsigned char> secret, std::span<const unsigned char> packet, std::span<unsigned char> out) {

        TABCRYPT_SODIUM_INIT

        if (secret.size() != KEY_SIZE) {
            return Error::InvalidKeySize;
        }
        if (packet.size() < OVERHEAD) {
            return Error::InvalidPacket;
        }

        const std::size_t size = packet.size() - OVERHEAD;
        if (out.size() < size) {
            return Error::BufferTooSmall;
        }

        std::copy_n(packet.begin() + NONCE_SIZE, size, out.begin());

        return Error::None;
    }
}
