#ifndef TABCRYPT_H
#define TABCRYPT_H

#include <cstddef>
#include <span>

namespace tabcrypt {

    // picked for https://en.wikipedia.org/wiki/ChaCha20-Poly1305
    constexpr std::size_t KEY_SIZE = 32;
    constexpr std::size_t NONCE_SIZE = 24;
    constexpr std::size_t TAG_SIZE = 16;
    constexpr std::size_t OVERHEAD = NONCE_SIZE + TAG_SIZE;

    enum class Error {
        None,
        InvalidKeySize,
        BufferTooSmall,
        InvalidPacket,
        AuthenticationFailed
    };

    // [nonce][ciphertext][tag]; out needs plaintext.size() + OVERHEAD bytes
    Error encrypt(std::span<const unsigned char> secret, std::span<const unsigned char> plaintext, std::span<unsigned char> out);

    // out needs packet.size() - OVERHEAD bytes
    Error decrypt(std::span<const unsigned char> secret, std::span<const unsigned char> packet, std::span<unsigned char> out);
}

#endif
