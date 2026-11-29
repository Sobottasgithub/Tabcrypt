#include <tablog.h>
#include <tabcrypt.h>

#include <string>
#include <memory>
#include <vector>

int main() {
    std::shared_ptr<tablog::Tablog> logger = std::make_shared<tablog::Tablog>();
    logger->configure("Tabcrypt-Test");

    bool success = true;
    auto check = [&](bool condition, const std::string &name) {
        if (condition) {
            logger->log(tablog::INFO, name + " passed");
        } else {
            logger->log(tablog::ERROR, name + " failed");
            success = false;
        }
    };

    const std::vector<unsigned char> secret(tabcrypt::KEY_SIZE, 't');
    const std::vector<unsigned char> message = {'H', 'E', 'L', 'L', 'O'};

    std::vector<unsigned char> packet(message.size() + tabcrypt::OVERHEAD);
    check(tabcrypt::encrypt(secret, message, packet) == tabcrypt::Error::None, "Encryption");

    std::vector<unsigned char> decryptedMessage(packet.size() - tabcrypt::OVERHEAD);
    check(tabcrypt::decrypt(secret, packet, decryptedMessage) == tabcrypt::Error::None
          && message == decryptedMessage, "Decryption");

    const std::vector<unsigned char> shortSecret(tabcrypt::KEY_SIZE - 1, 't');
    check(tabcrypt::encrypt(shortSecret, message, packet) == tabcrypt::Error::InvalidKeySize, "Invalid key size");

    std::vector<unsigned char> smallBuffer(message.size());
    check(tabcrypt::encrypt(secret, message, smallBuffer) == tabcrypt::Error::BufferTooSmall, "Buffer too small");

    const std::vector<unsigned char> shortPacket(tabcrypt::OVERHEAD - 1);
    check(tabcrypt::decrypt(secret, shortPacket, decryptedMessage) == tabcrypt::Error::InvalidPacket, "Invalid packet");

    if (success) {
        logger->log(tablog::INFO, "Encryption/Decryption successful!");
        return 0;
    } else {
        logger->log(tablog::ERROR, "Encryption/Decryption failed!");
        return -1;
    }
}
