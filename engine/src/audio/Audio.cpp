// Audio de Nioro Motor Grap: todo escrito desde cero.
#include "nioro/audio/Audio.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <random>

namespace nioro {

namespace {
constexpr double kTau = 6.283185307179586;

// Oscilador comun para efectos y musica.
struct Osc {
    double phase = 0;
    float noise[32] = {};
    std::mt19937 rng;
    std::uniform_real_distribution<float> dist{-1.0f, 1.0f};

    explicit Osc(uint32_t seed) : rng(seed) { refill(); }
    void refill() {
        for (float& n : noise) n = dist(rng);
    }
    float next(int wave, double freq, float duty) {
        phase += freq / kSampleRate;
        if (phase >= 1.0) {
            phase -= std::floor(phase);
            if (wave == 3) refill();
        }
        float p = static_cast<float>(phase);
        switch (wave) {
            case 0: return p < duty ? 0.8f : -0.8f;
            case 1: return (2.0f * p - 1.0f) * 0.8f;
            case 2: return std::sin(static_cast<float>(kTau) * p);
            case 3: return noise[static_cast<int>(p * 32) & 31];
            case 4: return 1.0f - 4.0f * std::fabs(p - 0.5f);
            default: return 0;
        }
    }
};
}  // namespace

std::vector<float> synthesize(const SfxParams& p, uint32_t seed) {
    float total = std::max(0.005f, p.attack + p.sustain + p.release);
    size_t n = static_cast<size_t>(total * kSampleRate);
    std::vector<float> out(n);
    Osc osc(seed);
    float lp = 0;
    float lpk = std::clamp(p.lowpass, 0.01f, 1.0f);
    lpk *= lpk;
    float f0 = std::max(1.0f, p.frequency), f1 = std::max(1.0f, p.frequencyEnd);
    for (size_t i = 0; i < n; ++i) {
        float t = static_cast<float>(i) / kSampleRate;
        float k = t / total;
        double f = f0 * std::pow(f1 / f0, k);
        if (p.arpeggio != 1.0f && k > 0.5f) f *= p.arpeggio;
        if (p.vibratoDepth > 0) f *= 1.0 + p.vibratoDepth * std::sin(kTau * p.vibratoSpeed * t);
        float s = osc.next(p.wave, f, p.duty);
        // Envolvente: subida, mantenida y caida.
        float env;
        if (t < p.attack) env = t / std::max(p.attack, 1e-4f);
        else if (t < p.attack + p.sustain) env = 1.0f;
        else {
            float r = (t - p.attack - p.sustain) / std::max(p.release, 1e-4f);
            env = std::max(0.0f, 1.0f - r);
            env *= env;
        }
        if (p.tremolo > 0) env *= 1.0f - p.tremolo * (0.5f + 0.5f * std::sin(static_cast<float>(kTau) * 9.0f * t));
        lp += lpk * (s - lp);
        out[i] = lp * env * p.volume;
    }
    return out;
}

namespace {
struct PresetEntry { const char* name; SfxParams p; };

SfxParams mk(int wave, float f0, float f1, float sus, float rel, float vol = 0.5f) {
    SfxParams p;
    p.wave = wave; p.frequency = f0; p.frequencyEnd = f1; p.sustain = sus; p.release = rel; p.volume = vol;
    return p;
}

const std::map<std::string, SfxParams>& presets() {
    static std::map<std::string, SfxParams> m = [] {
        std::map<std::string, SfxParams> r;
        SfxParams p;
        p = mk(0, 260, 640, 0.06f, 0.12f); p.duty = 0.4f; r["salto"] = p;
        p = mk(0, 988, 988, 0.05f, 0.22f, 0.4f); p.arpeggio = 1.335f; r["moneda"] = p;
        p = mk(3, 140, 30, 0.12f, 0.6f, 0.7f); p.lowpass = 0.55f; r["explosion"] = p;
        p = mk(3, 320, 80, 0.02f, 0.12f, 0.6f); p.lowpass = 0.7f; r["golpe"] = p;
        p = mk(0, 1300, 180, 0.02f, 0.16f, 0.35f); p.duty = 0.25f; r["disparo"] = p;
        p = mk(0, 300, 1000, 0.25f, 0.2f, 0.35f); p.vibratoDepth = 0.05f; p.vibratoSpeed = 14; r["poder"] = p;
        p = mk(0, 1100, 1100, 0.006f, 0.025f, 0.3f); r["click"] = p;
        p = mk(0, 520, 70, 0.35f, 0.35f, 0.4f); p.vibratoDepth = 0.04f; p.vibratoSpeed = 7; r["perder"] = p;
        p = mk(4, 523, 523, 0.18f, 0.35f, 0.6f); p.arpeggio = 1.5f; r["ganar"] = p;
        p = mk(2, 280, 950, 0.05f, 0.06f, 0.5f); r["burbuja"] = p;
        p = mk(2, 700, 150, 0.01f, 0.07f, 0.6f); r["pop"] = p;
        p = mk(2, 1200, 1900, 0.05f, 0.09f, 0.35f); p.tremolo = 0.6f; r["beso"] = p;
        p = mk(3, 900, 600, 0.06f, 0.1f, 0.45f); p.lowpass = 0.3f; p.tremolo = 0.9f; r["comer"] = p;
        p = mk(2, 320, 200, 0.45f, 0.7f, 0.35f); p.vibratoDepth = 0.03f; p.vibratoSpeed = 2; r["dormir"] = p;
        p = mk(4, 600, 1250, 0.04f, 0.12f, 0.55f); r["cambio"] = p;
        p = mk(0, 784, 784, 0.05f, 0.12f, 0.3f); p.arpeggio = 1.26f; r["punto"] = p;
        p = mk(0, 880, 880, 0.22f, 0.1f, 0.3f); p.vibratoDepth = 0.12f; p.vibratoSpeed = 10; r["alerta"] = p;
        p = mk(3, 220, 150, 0.01f, 0.05f, 0.3f); p.lowpass = 0.35f; r["paso"] = p;
        return r;
    }();
    return m;
}
}  // namespace

bool sfxPreset(const std::string& name, SfxParams& out) {
    auto it = presets().find(name);
    if (it == presets().end()) return false;
    out = it->second;
    return true;
}

std::vector<std::string> sfxPresetNames() {
    std::vector<std::string> r;
    for (const auto& kv : presets()) r.push_back(kv.first);
    return r;
}

// ---------------------------------------------------------------------------
// Musica
// ---------------------------------------------------------------------------
namespace {
struct Note { float freq; int steps; };

std::vector<Note> parseNotes(const std::string& s, int octaveShift) {
    std::vector<Note> notes;
    size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\t' || s[i] == '|' || s[i] == ',')) ++i;
        if (i >= s.size()) break;
        size_t j = i;
        while (j < s.size() && s[j] != ' ' && s[j] != '\n' && s[j] != '\t' && s[j] != '|' && s[j] != ',') ++j;
        std::string tok = s.substr(i, j - i);
        i = j;
        int steps = 1;
        size_t colon = tok.find(':');
        if (colon != std::string::npos) {
            steps = std::max(1, std::atoi(tok.c_str() + colon + 1));
            tok = tok.substr(0, colon);
        }
        if (tok.empty() || tok == "." || tok == "-" || tok == "R" || tok == "r") {
            notes.push_back({0, steps});
            continue;
        }
        static const int semis[7] = {9, 11, 0, 2, 4, 5, 7};  // A B C D E F G
        char L = static_cast<char>(std::toupper(static_cast<unsigned char>(tok[0])));
        if (L < 'A' || L > 'G') continue;
        int semi = semis[L - 'A'];
        size_t k = 1;
        while (k < tok.size() && (tok[k] == '#' || tok[k] == 'b')) {
            semi += tok[k] == '#' ? 1 : -1;
            ++k;
        }
        int octave = k < tok.size() ? std::atoi(tok.c_str() + k) : 4;
        int midi = 12 * (octave + 1 + octaveShift) + semi;
        notes.push_back({440.0f * std::pow(2.0f, (midi - 69) / 12.0f), steps});
    }
    return notes;
}
}  // namespace

std::vector<float> renderMusic(const std::vector<MusicTrack>& tracks, float bpm, int stepsPerBeat) {
    if (bpm <= 0) bpm = 120;
    if (stepsPerBeat <= 0) stepsPerBeat = 2;
    double stepSec = 60.0 / bpm / stepsPerBeat;
    std::vector<std::vector<Note>> parsed;
    size_t longest = 0;
    for (const auto& t : tracks) {
        parsed.push_back(parseNotes(t.notes, t.octaveShift));
        int steps = 0;
        for (const Note& n : parsed.back()) steps += n.steps;
        longest = std::max(longest, static_cast<size_t>(steps * stepSec * kSampleRate));
    }
    std::vector<float> out(longest, 0.0f);
    for (size_t ti = 0; ti < tracks.size(); ++ti) {
        const auto& notes = parsed[ti];
        if (notes.empty()) continue;
        const MusicTrack& t = tracks[ti];
        Osc osc(static_cast<uint32_t>(ti + 7));
        size_t pos = 0;
        size_t ni = 0;
        while (pos < out.size()) {  // las pistas cortas se repiten
            const Note& n = notes[ni];
            ni = (ni + 1) % notes.size();
            size_t len = static_cast<size_t>(n.steps * stepSec * kSampleRate);
            if (n.freq > 0) {
                float rel = std::min(t.release, static_cast<float>(len) / kSampleRate * 0.5f);
                size_t relStart = len - static_cast<size_t>(rel * kSampleRate);
                for (size_t i = 0; i < len && pos + i < out.size(); ++i) {
                    float env = 1.0f;
                    if (i < 200) env = i / 200.0f;
                    if (i >= relStart) env *= 1.0f - static_cast<float>(i - relStart) / std::max<size_t>(1, len - relStart);
                    out[pos + i] += osc.next(t.wave, n.freq, t.duty) * env * t.volume;
                }
            }
            pos += len;
            if (len == 0) break;
        }
    }
    return out;
}

// ---------------------------------------------------------------------------
// WAV
// ---------------------------------------------------------------------------
bool decodeWav(const uint8_t* d, size_t size, std::vector<float>& out, std::string* error) {
    auto fail = [&](const char* m) { if (error) *error = m; return false; };
    auto u16 = [&](size_t o) { return static_cast<uint32_t>(d[o] | (d[o + 1] << 8)); };
    auto u32 = [&](size_t o) { return static_cast<uint32_t>(d[o] | (d[o + 1] << 8) | (d[o + 2] << 16) | (uint32_t(d[o + 3]) << 24)); };
    if (size < 12 || std::memcmp(d, "RIFF", 4) || std::memcmp(d + 8, "WAVE", 4)) return fail("no es un WAV");
    uint32_t format = 0, channels = 0, rate = 0, bits = 0;
    const uint8_t* pcm = nullptr;
    size_t pcmSize = 0;
    size_t pos = 12;
    while (pos + 8 <= size) {
        uint32_t len = u32(pos + 4);
        size_t body = pos + 8;
        if (body + len > size) len = static_cast<uint32_t>(size - body);
        if (!std::memcmp(d + pos, "fmt ", 4) && len >= 16) {
            format = u16(body);
            channels = u16(body + 2);
            rate = u32(body + 4);
            bits = u16(body + 14);
            if (format == 0xFFFE && len >= 26) format = u16(body + 24);
        } else if (!std::memcmp(d + pos, "data", 4)) {
            pcm = d + body;
            pcmSize = len;
        }
        pos = body + len + (len & 1);
    }
    if (!pcm || channels == 0 || rate == 0) return fail("WAV incompleto");
    if (format != 1 && format != 3) return fail("WAV comprimido: no soportado");
    size_t bytes = bits / 8;
    if (bytes == 0) return fail("WAV invalido");
    size_t frames = pcmSize / (bytes * channels);
    std::vector<float> mono(frames);
    for (size_t f = 0; f < frames; ++f) {
        float sum = 0;
        for (uint32_t c = 0; c < channels; ++c) {
            const uint8_t* s = pcm + (f * channels + c) * bytes;
            float v = 0;
            if (format == 3 && bits == 32) { std::memcpy(&v, s, 4); }
            else if (bits == 8) v = (s[0] - 128) / 128.0f;
            else if (bits == 16) v = static_cast<int16_t>(s[0] | (s[1] << 8)) / 32768.0f;
            else if (bits == 24) v = static_cast<int32_t>((s[0] << 8) | (s[1] << 16) | (uint32_t(s[2]) << 24)) / 2147483648.0f;
            else if (bits == 32) v = static_cast<int32_t>(s[0] | (s[1] << 8) | (s[2] << 16) | (uint32_t(s[3]) << 24)) / 2147483648.0f;
            sum += v;
        }
        mono[f] = sum / channels;
    }
    if (rate == static_cast<uint32_t>(kSampleRate)) {
        out = std::move(mono);
        return true;
    }
    // Cambio de frecuencia de muestreo (interpolacion lineal).
    double ratio = static_cast<double>(rate) / kSampleRate;
    size_t n = static_cast<size_t>(frames / ratio);
    out.resize(n);
    for (size_t i = 0; i < n; ++i) {
        double src = i * ratio;
        size_t a = static_cast<size_t>(src);
        size_t b = std::min(a + 1, frames - 1);
        float t = static_cast<float>(src - a);
        out[i] = mono[a] * (1 - t) + mono[b] * t;
    }
    return true;
}

bool writeWav(const std::string& path, const std::vector<float>& s) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    auto w32 = [&](uint32_t v) { uint8_t b[4] = {uint8_t(v), uint8_t(v >> 8), uint8_t(v >> 16), uint8_t(v >> 24)}; std::fwrite(b, 1, 4, f); };
    auto w16 = [&](uint16_t v) { uint8_t b[2] = {uint8_t(v), uint8_t(v >> 8)}; std::fwrite(b, 1, 2, f); };
    uint32_t dataBytes = static_cast<uint32_t>(s.size() * 2);
    std::fwrite("RIFF", 1, 4, f); w32(36 + dataBytes); std::fwrite("WAVEfmt ", 1, 8, f);
    w32(16); w16(1); w16(1); w32(kSampleRate); w32(kSampleRate * 2); w16(2); w16(16);
    std::fwrite("data", 1, 4, f); w32(dataBytes);
    for (float v : s) w16(static_cast<uint16_t>(static_cast<int16_t>(std::clamp(v, -1.0f, 1.0f) * 32767)));
    std::fclose(f);
    return true;
}

// ---------------------------------------------------------------------------
// Mezclador
// ---------------------------------------------------------------------------
AudioEngine::AudioEngine() = default;
AudioEngine::~AudioEngine() { shutdown(); }

bool AudioEngine::init() {
    backend_ = AudioBackend::create(*this);
    return backend_ != nullptr;
}

void AudioEngine::shutdown() { backend_.reset(); }

int AudioEngine::addSound(std::vector<float> samples) {
    std::lock_guard<std::mutex> lock(mutex_);
    sounds_.push_back(std::make_shared<const std::vector<float>>(std::move(samples)));
    return static_cast<int>(sounds_.size() - 1);
}

int AudioEngine::play(int sound, float volume, float pitch, float pan, bool loop) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (sound < 0 || sound >= static_cast<int>(sounds_.size())) return -1;
    Voice v;
    v.sound = sound;
    v.volume = volume;
    v.pitch = pitch > 0.01f ? pitch : 0.01f;
    v.pan = std::clamp(pan, -1.0f, 1.0f);
    v.loop = loop;
    v.active = true;
    v.id = nextVoiceId_++;
    for (Voice& slot : voices_)
        if (!slot.active) { slot = v; return v.id; }
    if (voices_.size() < 48) {
        voices_.push_back(v);
    } else {
        // Sin huecos: reemplaza la voz mas avanzada.
        auto it = std::max_element(voices_.begin(), voices_.end(), [](const Voice& a, const Voice& b) { return a.pos < b.pos; });
        *it = v;
    }
    return v.id;
}

void AudioEngine::stop(int voice) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (Voice& v : voices_)
        if (v.id == voice) v.active = false;
}

void AudioEngine::setVoiceVolume(int voice, float volume) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (Voice& v : voices_)
        if (v.id == voice) v.volume = volume;
}

void AudioEngine::stopAll() {
    std::lock_guard<std::mutex> lock(mutex_);
    for (Voice& v : voices_) v.active = false;
    music_.active = false;
}

void AudioEngine::playMusic(int sound, float volume) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (sound < 0 || sound >= static_cast<int>(sounds_.size())) return;
    music_ = Voice{};
    music_.sound = sound;
    music_.volume = volume;
    music_.loop = true;
    music_.active = true;
}

void AudioEngine::stopMusic() {
    std::lock_guard<std::mutex> lock(mutex_);
    music_.active = false;
}

void AudioEngine::mix(float* out, int frames) {
    std::memset(out, 0, sizeof(float) * frames * 2);
    std::lock_guard<std::mutex> lock(mutex_);
    if (muted_) return;
    auto mixVoice = [&](Voice& v) {
        if (!v.active) return;
        const std::vector<float>& s = *sounds_[v.sound];
        if (s.empty()) { v.active = false; return; }
        float gl = v.volume * std::min(1.0f, 1.0f - v.pan), gr = v.volume * std::min(1.0f, 1.0f + v.pan);
        for (int i = 0; i < frames; ++i) {
            if (v.pos >= s.size() - 1) {
                if (v.loop) v.pos = std::fmod(v.pos, static_cast<double>(s.size() - 1 > 0 ? s.size() - 1 : 1));
                else { v.active = false; return; }
            }
            size_t a = static_cast<size_t>(v.pos);
            float t = static_cast<float>(v.pos - a);
            float x = s[a] * (1 - t) + s[std::min(a + 1, s.size() - 1)] * t;
            out[i * 2] += x * gl;
            out[i * 2 + 1] += x * gr;
            v.pos += v.pitch;
        }
    };
    for (Voice& v : voices_) mixVoice(v);
    mixVoice(music_);
    float m = master_;
    for (int i = 0; i < frames * 2; ++i) {
        float x = out[i] * m;
        // Limitador suave para que nunca "rompa".
        out[i] = std::fabs(x) < 0.9f ? x : std::tanh(x);
    }
}

}  // namespace nioro
