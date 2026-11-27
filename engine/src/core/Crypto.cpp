#include "nioro/core/Crypto.h"

#include <algorithm>
#include <cstring>

namespace nioro {

// ---------------------------------------------------------------------------
// SHA-256 (FIPS 180-4)
// ---------------------------------------------------------------------------
namespace {
const uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01,
    0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
    0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
    0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08,
    0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
inline uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
}  // namespace

Sha256::Sha256() {
    const uint32_t init[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    std::memcpy(h_, init, sizeof(h_));
}

void Sha256::block(const uint8_t* p) {
    uint32_t w[64];
    for (int i = 0; i < 16; ++i) w[i] = (uint32_t(p[i * 4]) << 24) | (uint32_t(p[i * 4 + 1]) << 16) | (uint32_t(p[i * 4 + 2]) << 8) | p[i * 4 + 3];
    for (int i = 16; i < 64; ++i) {
        uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = h_[0], b = h_[1], c = h_[2], d = h_[3], e = h_[4], f = h_[5], g = h_[6], h = h_[7];
    for (int i = 0; i < 64; ++i) {
        uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t t1 = h + S1 + ch + K[i] + w[i];
        uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
        uint32_t mj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t t2 = S0 + mj;
        h = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    h_[0] += a; h_[1] += b; h_[2] += c; h_[3] += d; h_[4] += e; h_[5] += f; h_[6] += g; h_[7] += h;
}

void Sha256::update(const uint8_t* data, size_t size) {
    total_ += size;
    while (size > 0) {
        if (bufLen_ == 0 && size >= 64) {
            block(data);
            data += 64;
            size -= 64;
            continue;
        }
        size_t n = std::min<size_t>(64 - bufLen_, size);
        std::memcpy(buf_ + bufLen_, data, n);
        bufLen_ += n;
        data += n;
        size -= n;
        if (bufLen_ == 64) {
            block(buf_);
            bufLen_ = 0;
        }
    }
}

std::array<uint8_t, 32> Sha256::finish() {
    uint64_t bits = total_ * 8;
    uint8_t pad = 0x80;
    update(&pad, 1);
    uint8_t zero = 0;
    while (bufLen_ != 56) update(&zero, 1);
    uint8_t len[8];
    for (int i = 0; i < 8; ++i) len[i] = static_cast<uint8_t>(bits >> (56 - i * 8));
    update(len, 8);
    std::array<uint8_t, 32> out{};
    for (int i = 0; i < 8; ++i)
        for (int k = 0; k < 4; ++k) out[i * 4 + k] = static_cast<uint8_t>(h_[i] >> (24 - k * 8));
    return out;
}

std::array<uint8_t, 32> Sha256::hash(const uint8_t* data, size_t size) {
    Sha256 s;
    s.update(data, size);
    return s.finish();
}

// ---------------------------------------------------------------------------
// RSA con multiplicacion de Montgomery (numeros de 32 bits por "limb")
// ---------------------------------------------------------------------------
namespace {
using Limbs = std::vector<uint32_t>;  // little-endian

Limbs fromBytes(const std::vector<uint8_t>& be, size_t limbs) {
    Limbs r(limbs, 0);
    for (size_t i = 0; i < be.size(); ++i) {
        size_t bit = (be.size() - 1 - i) * 8;
        if (bit / 32 < limbs) r[bit / 32] |= uint32_t(be[i]) << (bit % 32);
    }
    return r;
}

std::vector<uint8_t> toBytes(const Limbs& a, size_t len) {
    std::vector<uint8_t> out(len, 0);
    for (size_t i = 0; i < len; ++i) {
        size_t bit = (len - 1 - i) * 8;
        if (bit / 32 < a.size()) out[i] = static_cast<uint8_t>(a[bit / 32] >> (bit % 32));
    }
    return out;
}

bool geq(const Limbs& a, const Limbs& b) {
    for (size_t i = a.size(); i-- > 0;) {
        if (a[i] != b[i]) return a[i] > b[i];
    }
    return true;
}

void subInPlace(Limbs& a, const Limbs& b) {
    int64_t borrow = 0;
    for (size_t i = 0; i < a.size(); ++i) {
        int64_t d = int64_t(a[i]) - b[i] - borrow;
        borrow = d < 0 ? 1 : 0;
        a[i] = static_cast<uint32_t>(d);
    }
}

struct Mont {
    Limbs n;
    uint32_t n0inv;
    size_t s;

    explicit Mont(const Limbs& mod) : n(mod), s(mod.size()) {
        // n0inv = -n^-1 mod 2^32 (Newton)
        uint32_t x = 1;
        for (int i = 0; i < 5; ++i) x *= 2 - n[0] * x;
        n0inv = ~x + 1;
    }

    Limbs mul(const Limbs& a, const Limbs& b) const {
        std::vector<uint32_t> t(s + 2, 0);
        for (size_t i = 0; i < s; ++i) {
            uint64_t C = 0;
            for (size_t j = 0; j < s; ++j) {
                uint64_t cs = uint64_t(t[j]) + uint64_t(a[j]) * b[i] + C;
                t[j] = static_cast<uint32_t>(cs);
                C = cs >> 32;
            }
            uint64_t cs = uint64_t(t[s]) + C;
            t[s] = static_cast<uint32_t>(cs);
            t[s + 1] = static_cast<uint32_t>(cs >> 32);
            uint32_t m = t[0] * n0inv;
            cs = uint64_t(t[0]) + uint64_t(m) * n[0];
            C = cs >> 32;
            for (size_t j = 1; j < s; ++j) {
                cs = uint64_t(t[j]) + uint64_t(m) * n[j] + C;
                t[j - 1] = static_cast<uint32_t>(cs);
                C = cs >> 32;
            }
            cs = uint64_t(t[s]) + C;
            t[s - 1] = static_cast<uint32_t>(cs);
            t[s] = t[s + 1] + static_cast<uint32_t>(cs >> 32);
        }
        Limbs r(t.begin(), t.begin() + s);
        if (t[s] != 0 || geq(r, n)) subInPlace(r, n);
        return r;
    }

    // R^2 mod n por duplicaciones sucesivas.
    Limbs r2() const {
        Limbs x(s, 0);
        x[0] = 1;
        for (size_t i = 0; i < s * 64; ++i) {
            uint32_t carry = 0;
            for (size_t k = 0; k < s; ++k) {
                uint32_t nc = x[k] >> 31;
                x[k] = (x[k] << 1) | carry;
                carry = nc;
            }
            if (carry || geq(x, n)) subInPlace(x, n);
        }
        return x;
    }
};
}  // namespace

std::vector<uint8_t> rsaSignSha256(const std::vector<uint8_t>& modulus, const std::vector<uint8_t>& privateExp,
                                   const std::array<uint8_t, 32>& digest) {
    size_t k = modulus.size();
    // EM = 00 01 FF..FF 00 || DigestInfo(SHA-256) || hash
    static const uint8_t prefix[] = {0x30, 0x31, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65,
                                     0x03, 0x04, 0x02, 0x01, 0x05, 0x00, 0x04, 0x20};
    std::vector<uint8_t> em(k, 0xFF);
    em[0] = 0x00;
    em[1] = 0x01;
    size_t tLen = sizeof(prefix) + 32;
    em[k - tLen - 1] = 0x00;
    std::memcpy(&em[k - tLen], prefix, sizeof(prefix));
    std::memcpy(&em[k - 32], digest.data(), 32);

    size_t limbs = (k + 3) / 4;
    Limbs n = fromBytes(modulus, limbs), d = fromBytes(privateExp, limbs), m = fromBytes(em, limbs);
    Mont mont(n);
    Limbs R2 = mont.r2();
    Limbs one(limbs, 0);
    one[0] = 1;
    Limbs base = mont.mul(m, R2);
    Limbs acc = mont.mul(one, R2);
    for (size_t i = privateExp.size() * 8; i-- > 0;) {
        acc = mont.mul(acc, acc);
        if ((d[i / 32] >> (i % 32)) & 1) acc = mont.mul(acc, base);
    }
    acc = mont.mul(acc, one);
    return toBytes(acc, k);
}

}  // namespace nioro
