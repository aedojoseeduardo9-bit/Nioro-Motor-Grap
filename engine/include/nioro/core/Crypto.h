// Nioro Motor Grap - Criptografia propia: SHA-256 y firma RSA (PKCS#1 v1.5).
// Se usa para firmar los APK que compila la aplicacion.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace nioro {

class Sha256 {
public:
    Sha256();
    void update(const uint8_t* data, size_t size);
    std::array<uint8_t, 32> finish();
    static std::array<uint8_t, 32> hash(const uint8_t* data, size_t size);

private:
    void block(const uint8_t* p);
    uint32_t h_[8];
    uint8_t buf_[64];
    size_t bufLen_ = 0;
    uint64_t total_ = 0;
};

// Firma RSA PKCS#1 v1.5 de un resumen SHA-256. modulus y privateExp en big-endian.
std::vector<uint8_t> rsaSignSha256(const std::vector<uint8_t>& modulus, const std::vector<uint8_t>& privateExp,
                                   const std::array<uint8_t, 32>& digest);

}  // namespace nioro
