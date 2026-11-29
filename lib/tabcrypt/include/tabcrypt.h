#ifndef TABCRYPT_H
#define TABCRYPT_H

#include <cstddef>
#include <span>

namespace tabcrypt {

    // picked for https://en.wikipedia.org/wiki/ChaCha20-Poly1305
    constexpr std::size_t KEY_SIZE = 32;
    constexpr std::size_t NONCE_SIZE = 24;
    constexpr std::size_t CHECKSUM_SIZE = 16;
    constexpr std::size_t OVERHEAD = NONCE_SIZE + CHECKSUM_SIZE;

    enum class Error {
        None,
        InvalidKeySize,
        BufferTooSmall,
        InvalidCyphertext,
        AuthenticationFailed,
        SodiumInitFailed
    };

    // [nonce][ciphertext][checksum]; out needs plaintext.size() + OVERHEAD bytes
    Error encrypt(std::span<const unsigned char> secret, std::span<const unsigned char> plaintext, std::span<unsigned char> out);

    // out needs cyphertext.size() - OVERHEAD bytes
    Error decrypt(std::span<const unsigned char> secret, std::span<const unsigned char> cyphertext, std::span<unsigned char> out);
}

#endif
