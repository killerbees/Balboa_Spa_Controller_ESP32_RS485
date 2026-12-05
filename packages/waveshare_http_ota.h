#pragma once

#include <array>
#include <cstdint>
#include <string>

#include <esp_random.h>
#include <mbedtls/md.h>

namespace esphome::balboa_spa {

class HttpOtaAuthorization {
 public:
  std::string challenge(uint32_t now) {
    if (have_challenge_reply_ && now - last_challenge_reply_ < 1000) return {};
    have_challenge_reply_ = true;
    last_challenge_reply_ = now;
    if (nonce_.empty() || now - issued_at_ >= VALID_MS) {
      std::array<uint8_t, 16> random{};
      esp_fill_random(random.data(), random.size());
      nonce_ = hex_(random.data(), random.size());
      issued_at_ = now;
    }
    return nonce_;
  }

  bool authorize(const std::string &payload, const std::string &key,
                 uint32_t now, std::string &digest) {
    // FLASH <32-character nonce> <32-character MD5> <64-character HMAC>
    if (payload.size() != 136 || payload.compare(0, 6, "FLASH ") != 0 ||
        payload[38] != ' ' || payload[71] != ' ' || nonce_.empty() ||
        now - issued_at_ >= VALID_MS || payload.compare(6, 32, nonce_) != 0)
      return false;

    const auto candidate = payload.substr(39, 32);
    if (candidate.find_first_not_of("0123456789abcdef") != std::string::npos) return false;

    const std::string message = "balboa/waveshare/ota/v1 " + payload.substr(6, 65);
    std::array<uint8_t, 32> mac{};
    const auto *info = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
    if (info == nullptr ||
        mbedtls_md_hmac(info, reinterpret_cast<const uint8_t *>(key.data()), key.size(),
                       reinterpret_cast<const uint8_t *>(message.data()), message.size(),
                       mac.data()) != 0)
      return false;

    const auto expected = hex_(mac.data(), mac.size());
    unsigned difference = 0;
    for (size_t i = 0; i < expected.size(); i++) difference |= expected[i] ^ payload[72 + i];
    if (difference != 0) return false;

    nonce_.clear();
    digest = candidate;
    return true;
  }

 private:
  static constexpr uint32_t VALID_MS = 60000;
  static std::string hex_(const uint8_t *bytes, size_t size) {
    constexpr char DIGITS[] = "0123456789abcdef";
    std::string result(size * 2, '0');
    for (size_t i = 0; i < size; i++) {
      result[i * 2] = DIGITS[bytes[i] >> 4];
      result[i * 2 + 1] = DIGITS[bytes[i] & 0x0f];
    }
    return result;
  }

  uint32_t issued_at_{0};
  uint32_t last_challenge_reply_{0};
  bool have_challenge_reply_{false};
  std::string nonce_;
};

}  // namespace esphome::balboa_spa
