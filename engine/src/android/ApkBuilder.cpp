#include "nioro/android/ApkBuilder.h"

#include <cctype>
#include <cstring>

#include "nioro/core/Crypto.h"
#include "nioro/core/Inflate.h"
#include "nioro/core/Zip.h"

namespace nioro {

namespace {
#include "NioroKey.inc"

uint16_t rd16(const uint8_t* p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }
uint32_t rd32(const uint8_t* p) { return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24); }
void wr16(std::vector<uint8_t>& v, uint32_t x) { v.push_back(uint8_t(x)); v.push_back(uint8_t(x >> 8)); }
void wr32(std::vector<uint8_t>& v, uint32_t x) { wr16(v, x & 0xFFFF); wr16(v, x >> 16); }
void wr64(std::vector<uint8_t>& v, uint64_t x) { wr32(v, uint32_t(x)); wr32(v, uint32_t(x >> 32)); }
void put32At(std::vector<uint8_t>& v, size_t at, uint32_t x) {
    for (int i = 0; i < 4; ++i) v[at + i] = uint8_t(x >> (i * 8));
}
std::vector<uint8_t> lp(const std::vector<uint8_t>& x) {  // prefijo de longitud (uint32)
    std::vector<uint8_t> r;
    wr32(r, static_cast<uint32_t>(x.size()));
    r.insert(r.end(), x.begin(), x.end());
    return r;
}
void append(std::vector<uint8_t>& a, const std::vector<uint8_t>& b) { a.insert(a.end(), b.begin(), b.end()); }

// --- Lector ZIP ---
struct ZEntry {
    std::string name;
    uint16_t flags = 0, method = 0, time = 0, date = 0, versionMade = 20;
    uint32_t crc = 0, csize = 0, usize = 0, local = 0, extAttr = 0;
};

bool readZip(const std::vector<uint8_t>& z, std::vector<ZEntry>& entries, std::string& err) {
    if (z.size() < 22) { err = "plantilla APK vacia"; return false; }
    size_t eocd = std::string::npos;
    for (size_t i = z.size() - 22 + 1; i-- > 0 && z.size() - i < 65557;)
        if (rd32(&z[i]) == 0x06054b50) { eocd = i; break; }
    if (eocd == std::string::npos) { err = "la plantilla no es un ZIP valido"; return false; }
    uint16_t count = rd16(&z[eocd + 10]);
    size_t p = rd32(&z[eocd + 16]);
    for (uint16_t i = 0; i < count; ++i) {
        if (p + 46 > z.size() || rd32(&z[p]) != 0x02014b50) { err = "directorio ZIP danado"; return false; }
        ZEntry e;
        e.versionMade = rd16(&z[p + 4]);
        e.flags = rd16(&z[p + 8]);
        e.method = rd16(&z[p + 10]);
        e.time = rd16(&z[p + 12]);
        e.date = rd16(&z[p + 14]);
        e.crc = rd32(&z[p + 16]);
        e.csize = rd32(&z[p + 20]);
        e.usize = rd32(&z[p + 24]);
        uint16_t nl = rd16(&z[p + 28]), xl = rd16(&z[p + 30]), cl = rd16(&z[p + 32]);
        e.extAttr = rd32(&z[p + 38]);
        e.local = rd32(&z[p + 42]);
        e.name.assign(reinterpret_cast<const char*>(&z[p + 46]), nl);
        entries.push_back(e);
        p += 46 + nl + xl + cl;
    }
    return true;
}

const uint8_t* entryData(const std::vector<uint8_t>& z, const ZEntry& e) {
    if (e.local + 30 > z.size()) return nullptr;
    const uint8_t* lh = &z[e.local];
    if (rd32(lh) != 0x04034b50) return nullptr;
    size_t start = e.local + 30 + rd16(lh + 26) + rd16(lh + 28);
    if (start + e.csize > z.size()) return nullptr;
    return &z[start];
}

// --- Escritor ZIP con alineacion (como zipalign) ---
struct ZOut {
    std::vector<uint8_t> data;
    struct Cd { std::string name; uint16_t method, time, date, versionMade; uint32_t crc, csize, usize, offset, extAttr; };
    std::vector<Cd> cd;

    void add(const std::string& name, uint16_t method, uint32_t crc, uint32_t csize, uint32_t usize, const uint8_t* bytes,
             uint16_t time, uint16_t date, uint32_t extAttr, uint16_t versionMade, uint32_t align) {
        uint32_t offset = static_cast<uint32_t>(data.size());
        std::vector<uint8_t> extra;
        if (method == 0 && align > 1) {
            size_t base = data.size() + 30 + name.size() + 6;
            size_t pad = (align - base % align) % align;
            wr16(extra, 0xD935);
            wr16(extra, static_cast<uint32_t>(2 + pad));
            wr16(extra, align);
            extra.insert(extra.end(), pad, 0);
        }
        wr32(data, 0x04034b50);
        wr16(data, 20);
        wr16(data, 0x0800);  // nombres en UTF-8, sin descriptor de datos
        wr16(data, method);
        wr16(data, time);
        wr16(data, date);
        wr32(data, crc);
        wr32(data, csize);
        wr32(data, usize);
        wr16(data, static_cast<uint32_t>(name.size()));
        wr16(data, static_cast<uint32_t>(extra.size()));
        data.insert(data.end(), name.begin(), name.end());
        append(data, extra);
        data.insert(data.end(), bytes, bytes + csize);
        cd.push_back({name, method, time, date, versionMade, crc, csize, usize, offset, extAttr});
    }

    std::vector<uint8_t> finish() {
        std::vector<uint8_t> out = data;
        uint32_t cdStart = static_cast<uint32_t>(out.size());
        for (const Cd& e : cd) {
            wr32(out, 0x02014b50);
            wr16(out, e.versionMade);
            wr16(out, 20);
            wr16(out, 0x0800);
            wr16(out, e.method);
            wr16(out, e.time);
            wr16(out, e.date);
            wr32(out, e.crc);
            wr32(out, e.csize);
            wr32(out, e.usize);
            wr16(out, static_cast<uint32_t>(e.name.size()));
            wr16(out, 0); wr16(out, 0); wr16(out, 0); wr16(out, 0);
            wr32(out, e.extAttr);
            wr32(out, e.offset);
            out.insert(out.end(), e.name.begin(), e.name.end());
        }
        uint32_t cdSize = static_cast<uint32_t>(out.size()) - cdStart;
        wr32(out, 0x06054b50);
        wr16(out, 0); wr16(out, 0);
        wr16(out, static_cast<uint32_t>(cd.size()));
        wr16(out, static_cast<uint32_t>(cd.size()));
        wr32(out, cdSize);
        wr32(out, cdStart);
        wr16(out, 0);
        return out;
    }
};

// --- Texto UTF-8 <-> UTF-16 para el manifiesto binario ---
std::u16string toU16(const std::string& s) {
    std::u16string r;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = s[i];
        uint32_t cp;
        if (c < 0x80) { cp = c; i += 1; }
        else if ((c >> 5) == 6 && i + 1 < s.size()) { cp = ((c & 0x1F) << 6) | (s[i + 1] & 0x3F); i += 2; }
        else if ((c >> 4) == 14 && i + 2 < s.size()) { cp = ((c & 0x0F) << 12) | ((s[i + 1] & 0x3F) << 6) | (s[i + 2] & 0x3F); i += 3; }
        else if (i + 3 < s.size()) { cp = ((c & 0x07) << 18) | ((s[i + 1] & 0x3F) << 12) | ((s[i + 2] & 0x3F) << 6) | (s[i + 3] & 0x3F); i += 4; }
        else { cp = '?'; i += 1; }
        if (cp >= 0x10000) { cp -= 0x10000; r += char16_t(0xD800 + (cp >> 10)); r += char16_t(0xDC00 + (cp & 0x3FF)); }
        else r += char16_t(cp);
    }
    return r;
}
std::string toU8(const std::u16string& s) {
    std::string r;
    for (size_t i = 0; i < s.size(); ++i) {
        uint32_t cp = s[i];
        if (cp >= 0xD800 && cp < 0xDC00 && i + 1 < s.size()) { cp = 0x10000 + ((cp - 0xD800) << 10) + (s[i + 1] - 0xDC00); ++i; }
        if (cp < 0x80) r += char(cp);
        else if (cp < 0x800) { r += char(0xC0 | (cp >> 6)); r += char(0x80 | (cp & 0x3F)); }
        else if (cp < 0x10000) { r += char(0xE0 | (cp >> 12)); r += char(0x80 | ((cp >> 6) & 0x3F)); r += char(0x80 | (cp & 0x3F)); }
        else { r += char(0xF0 | (cp >> 18)); r += char(0x80 | ((cp >> 12) & 0x3F)); r += char(0x80 | ((cp >> 6) & 0x3F)); r += char(0x80 | (cp & 0x3F)); }
    }
    return r;
}
}  // namespace

std::string makeAppId(const std::string& name) {
    std::string seg;
    for (unsigned char c : name) {
        if (std::isalnum(c)) seg += static_cast<char>(std::tolower(c));
    }
    if (seg.empty() || std::isdigit(static_cast<unsigned char>(seg[0]))) seg = "juego" + seg;
    return "com.nioro." + seg;
}

// Reescribe la tabla de textos del manifiesto binario (AXML).
bool rewriteManifest(const std::vector<uint8_t>& x, const std::vector<std::pair<std::string, std::string>>& replace,
                     bool prefixMatchFirst, std::vector<uint8_t>& out) {
    if (x.size() < 36 || rd16(&x[0]) != 0x0003 || rd16(&x[8]) != 0x0001) return false;
    const size_t pool = 8;
    uint16_t headerSize = rd16(&x[pool + 2]);
    uint32_t chunkSize = rd32(&x[pool + 4]);
    uint32_t count = rd32(&x[pool + 8]), styles = rd32(&x[pool + 12]), flags = rd32(&x[pool + 16]);
    uint32_t stringsStart = rd32(&x[pool + 20]), stylesStart = rd32(&x[pool + 24]);
    bool utf8 = (flags & 0x100) != 0;
    if (pool + chunkSize > x.size()) return false;

    std::vector<std::string> strs(count);
    for (uint32_t i = 0; i < count; ++i) {
        size_t p = pool + stringsStart + rd32(&x[pool + headerSize + i * 4]);
        if (utf8) {
            size_t q = p;
            if (x[q] & 0x80) q += 2; else q += 1;  // longitud en caracteres
            size_t blen = x[q];
            if (blen & 0x80) { blen = ((blen & 0x7F) << 8) | x[q + 1]; q += 2; } else q += 1;
            strs[i].assign(reinterpret_cast<const char*>(&x[q]), blen);
        } else {
            size_t len = rd16(&x[p]);
            size_t q = p + 2;
            if (len & 0x8000) { len = ((len & 0x7FFF) << 16) | rd16(&x[p + 2]); q += 2; }
            std::u16string u(len, u'\0');
            for (size_t k = 0; k < len; ++k) u[k] = static_cast<char16_t>(rd16(&x[q + k * 2]));
            strs[i] = toU8(u);
        }
    }
    for (std::string& s : strs)
        for (size_t r = 0; r < replace.size(); ++r) {
            const auto& [from, to] = replace[r];
            if (s == from) { s = to; break; }
            if (r == 0 && prefixMatchFirst && s.rfind(from + ".", 0) == 0) { s = to + s.substr(from.size()); break; }
        }

    std::vector<uint8_t> data;
    std::vector<uint32_t> offsets;
    for (const std::string& s : strs) {
        offsets.push_back(static_cast<uint32_t>(data.size()));
        if (utf8) {
            size_t chars = toU16(s).size(), bytes = s.size();
            if (chars > 0x7F) { data.push_back(uint8_t(0x80 | (chars >> 8))); data.push_back(uint8_t(chars)); } else data.push_back(uint8_t(chars));
            if (bytes > 0x7F) { data.push_back(uint8_t(0x80 | (bytes >> 8))); data.push_back(uint8_t(bytes)); } else data.push_back(uint8_t(bytes));
            data.insert(data.end(), s.begin(), s.end());
            data.push_back(0);
        } else {
            std::u16string u = toU16(s);
            if (u.size() > 0x7FFF) { wr16(data, 0x8000 | (u.size() >> 16)); wr16(data, u.size() & 0xFFFF); } else wr16(data, static_cast<uint32_t>(u.size()));
            for (char16_t c : u) wr16(data, c);
            wr16(data, 0);
        }
    }
    while (data.size() % 4) data.push_back(0);
    std::vector<uint8_t> styleOffsets(x.begin() + pool + headerSize + count * 4, x.begin() + pool + headerSize + count * 4 + styles * 4);
    std::vector<uint8_t> styleData;
    if (styles) styleData.assign(x.begin() + pool + stylesStart, x.begin() + pool + chunkSize);

    std::vector<uint8_t> chunk(x.begin() + pool, x.begin() + pool + headerSize);
    for (uint32_t o : offsets) wr32(chunk, o);
    append(chunk, styleOffsets);
    uint32_t newStringsStart = headerSize + count * 4 + styles * 4;
    append(chunk, data);
    uint32_t newStylesStart = styles ? static_cast<uint32_t>(chunk.size()) : 0;
    append(chunk, styleData);
    put32At(chunk, 4, static_cast<uint32_t>(chunk.size()));
    put32At(chunk, 20, newStringsStart);
    put32At(chunk, 24, newStylesStart);

    out.assign(x.begin(), x.begin() + pool);
    append(out, chunk);
    out.insert(out.end(), x.begin() + pool + chunkSize, x.end());
    put32At(out, 4, static_cast<uint32_t>(out.size()));
    return true;
}

// APK Signature Scheme v2: bloque de firma entre los datos y el directorio central.
std::vector<uint8_t> signApkV2(const std::vector<uint8_t>& z) {
    size_t eocd = z.size() - 22;
    while (eocd > 0 && rd32(&z[eocd]) != 0x06054b50) --eocd;
    uint32_t cdOffset = rd32(&z[eocd + 16]);

    // Resumen por trozos de 1 MB de: contenido, directorio central, fin de directorio.
    const std::pair<size_t, size_t> sections[3] = {{0, cdOffset}, {cdOffset, eocd}, {eocd, z.size()}};
    std::vector<uint8_t> chunkDigests;
    uint32_t chunks = 0;
    for (const auto& [a, b] : sections) {
        for (size_t off = a; off < b; off += 1 << 20) {
            size_t len = std::min<size_t>(1 << 20, b - off);
            Sha256 h;
            uint8_t head[5] = {0xa5, uint8_t(len), uint8_t(len >> 8), uint8_t(len >> 16), uint8_t(len >> 24)};
            h.update(head, 5);
            h.update(&z[off], len);
            auto d = h.finish();
            chunkDigests.insert(chunkDigests.end(), d.begin(), d.end());
            ++chunks;
        }
    }
    Sha256 top;
    uint8_t head[5] = {0x5a, uint8_t(chunks), uint8_t(chunks >> 8), uint8_t(chunks >> 16), uint8_t(chunks >> 24)};
    top.update(head, 5);
    top.update(chunkDigests.data(), chunkDigests.size());
    auto digest = top.finish();

    const uint32_t kAlg = 0x0103;  // RSASSA-PKCS1-v1_5 + SHA-256
    std::vector<uint8_t> oneDigest;
    wr32(oneDigest, kAlg);
    append(oneDigest, lp(std::vector<uint8_t>(digest.begin(), digest.end())));
    std::vector<uint8_t> signedData;
    append(signedData, lp(lp(oneDigest)));
    append(signedData, lp(lp(std::vector<uint8_t>(kNioroCert, kNioroCert + kNioroCertSize))));
    append(signedData, lp({}));

    auto sigDigest = Sha256::hash(signedData.data(), signedData.size());
    auto signature = rsaSignSha256(std::vector<uint8_t>(kNioroKeyModulus, kNioroKeyModulus + kNioroKeyModulusSize),
                                   std::vector<uint8_t>(kNioroKeyPrivateExp, kNioroKeyPrivateExp + kNioroKeyPrivateExpSize),
                                   sigDigest);
    std::vector<uint8_t> oneSig;
    wr32(oneSig, kAlg);
    append(oneSig, lp(signature));

    std::vector<uint8_t> signer;
    append(signer, lp(signedData));
    append(signer, lp(lp(oneSig)));
    append(signer, lp(std::vector<uint8_t>(kNioroPublicKey, kNioroPublicKey + kNioroPublicKeySize)));
    std::vector<uint8_t> value = lp(lp(signer));

    std::vector<uint8_t> pairs;
    wr64(pairs, 4 + value.size());
    wr32(pairs, 0x7109871a);
    append(pairs, value);
    uint64_t blockSize = pairs.size() + 8 + 16;
    std::vector<uint8_t> block;
    wr64(block, blockSize);
    append(block, pairs);
    wr64(block, blockSize);
    const char* magic = "APK Sig Block 42";
    block.insert(block.end(), magic, magic + 16);

    std::vector<uint8_t> out(z.begin(), z.begin() + cdOffset);
    append(out, block);
    out.insert(out.end(), z.begin() + cdOffset, z.end());
    size_t newEocd = eocd + block.size();
    put32At(out, newEocd + 16, static_cast<uint32_t>(cdOffset + block.size()));
    return out;
}

bool buildApk(const std::vector<uint8_t>& templ, const ApkOptions& opt, std::vector<uint8_t>& out, std::string& error) {
    std::vector<ZEntry> entries;
    if (!readZip(templ, entries, error)) return false;
    ZOut zo;
    bool manifestDone = false;
    for (const ZEntry& e : entries) {
        const std::string& n = e.name;
        bool signature = n.rfind("META-INF/", 0) == 0 &&
                         (n == "META-INF/MANIFEST.MF" ||
                          (n.size() > 4 &&
                           (n.compare(n.size() - 3, 3, ".SF") == 0 || n.compare(n.size() - 4, 4, ".RSA") == 0 ||
                            n.compare(n.size() - 3, 3, ".EC") == 0 || n.compare(n.size() - 4, 4, ".DSA") == 0)));
        if (signature || n.rfind("assets/game/", 0) == 0) continue;
        const uint8_t* raw = entryData(templ, e);
        if (!raw) { error = "no se pudo leer " + n + " de la plantilla"; return false; }
        if (n == "AndroidManifest.xml") {
            std::vector<uint8_t> plain;
            if (e.method == 8) {
                if (!inflateRaw(raw, e.csize, plain)) { error = "manifiesto danado"; return false; }
            } else plain.assign(raw, raw + e.csize);
            std::vector<uint8_t> fixed;
            if (!rewriteManifest(plain, {{kApkTemplateId, opt.appId}, {kApkTemplateLabel, opt.appName}}, true, fixed)) {
                error = "no se pudo modificar el manifiesto";
                return false;
            }
            zo.add(n, 0, crc32(fixed.data(), fixed.size()), static_cast<uint32_t>(fixed.size()),
                   static_cast<uint32_t>(fixed.size()), fixed.data(), e.time, e.date, e.extAttr, e.versionMade, 4);
            manifestDone = true;
            continue;
        }
        uint32_t align = 4;
        if (e.method == 0 && n.size() > 3 && n.compare(n.size() - 3, 3, ".so") == 0) align = 16384;
        zo.add(n, e.method, e.crc, e.csize, e.usize, raw, e.time, e.date, e.extAttr, e.versionMade, align);
    }
    if (!manifestDone) { error = "la plantilla no tiene AndroidManifest.xml"; return false; }
    for (const auto& [path, data] : opt.gameFiles) {
        std::string name = "assets/game/" + path;
        zo.add(name, 0, crc32(data.data(), data.size()), static_cast<uint32_t>(data.size()),
               static_cast<uint32_t>(data.size()), data.data(), 0, 0x21, 0, 20, 4);
    }
    out = signApkV2(zo.finish());
    return true;
}

}  // namespace nioro

// Solo para las pruebas: firma un mensaje con la clave de pruebas.
std::vector<uint8_t> nioroTestSign(const std::string& msg) {
    auto d = nioro::Sha256::hash(reinterpret_cast<const uint8_t*>(msg.data()), msg.size());
    return nioro::rsaSignSha256(std::vector<uint8_t>(nioro::kNioroKeyModulus, nioro::kNioroKeyModulus + nioro::kNioroKeyModulusSize),
                                std::vector<uint8_t>(nioro::kNioroKeyPrivateExp, nioro::kNioroKeyPrivateExp + nioro::kNioroKeyPrivateExpSize), d);
}
