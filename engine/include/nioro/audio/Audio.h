// Nioro Motor Grap - Audio propio: mezclador, sintetizador de efectos,
// secuenciador de musica y lector de WAV. Sin librerias externas.
#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace nioro {

constexpr int kSampleRate = 44100;

// Parametros del sintetizador de efectos (estilo "chiptune").
struct SfxParams {
    int wave = 0;              // 0 cuadrada, 1 sierra, 2 seno, 3 ruido, 4 triangulo
    float frequency = 440;     // Hz al empezar
    float frequencyEnd = 440;  // Hz al terminar (deslizamiento)
    float attack = 0.005f;     // segundos
    float sustain = 0.08f;
    float release = 0.15f;
    float volume = 0.6f;
    float duty = 0.5f;         // ancho del pulso (onda cuadrada)
    float vibratoDepth = 0;    // 0..1 (fraccion de la frecuencia)
    float vibratoSpeed = 0;    // Hz
    float arpeggio = 1.0f;     // multiplica la frecuencia a mitad del sonido (1 = nada)
    float lowpass = 1.0f;      // 0..1 (1 = sin filtro)
    float tremolo = 0;         // 0..1
};

// Genera un sonido (mono, 44100 Hz) a partir de parametros.
std::vector<float> synthesize(const SfxParams& p, uint32_t seed = 1);

// Efectos listos: "salto", "moneda", "explosion", "golpe", "disparo", "poder",
// "click", "perder", "ganar", "burbuja", "pop", "beso", "comer", "dormir",
// "cambio", "punto", "alerta", "paso". Devuelve false si no existe.
bool sfxPreset(const std::string& name, SfxParams& out);
std::vector<std::string> sfxPresetNames();

// Pista de musica: notas como "C4 E4 G4:2 . A#3 Bb3:4" (":n" = duracion en pasos,
// "." o "-" = silencio). Cada paso dura 1/stepsPerBeat de pulso.
struct MusicTrack {
    std::string notes;
    int wave = 0;
    float volume = 0.25f;
    float duty = 0.5f;
    float release = 0.05f;
    int octaveShift = 0;
};
std::vector<float> renderMusic(const std::vector<MusicTrack>& tracks, float bpm, int stepsPerBeat);

// Lee un WAV PCM (8/16/24/32 bits o float), lo pasa a mono 44100 Hz.
bool decodeWav(const uint8_t* data, size_t size, std::vector<float>& out, std::string* error = nullptr);
// Guarda un sonido mono como WAV de 16 bits (para pruebas y para exportar).
bool writeWav(const std::string& path, const std::vector<float>& samples);

class AudioBackend;

class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();

    // Abre la salida de sonido del sistema. Si no hay, el motor sigue sin sonido.
    bool init();
    void shutdown();
    bool hasOutput() const { return backend_ != nullptr; }

    int addSound(std::vector<float> samples);  // devuelve el id
    // Reproduce un sonido. Devuelve el id de la voz (para pararla) o -1.
    int play(int sound, float volume = 1.0f, float pitch = 1.0f, float pan = 0.0f, bool loop = false);
    void stop(int voice);
    void stopAll();
    void setVoiceVolume(int voice, float volume);

    // Musica: un canal aparte que se repite.
    void playMusic(int sound, float volume = 0.5f);
    void stopMusic();

    void setMasterVolume(float v) { master_ = v; }
    float masterVolume() const { return master_; }
    void setMuted(bool m) { muted_ = m; }

    // Mezcla frames en stereo intercalado (lo llama el hilo de audio).
    void mix(float* out, int frames);

private:
    struct Voice {
        int sound = -1;
        double pos = 0;
        float volume = 1, pitch = 1, pan = 0;
        bool loop = false, active = false;
        int id = 0;
    };
    std::vector<std::shared_ptr<const std::vector<float>>> sounds_;
    std::vector<Voice> voices_;
    Voice music_;
    std::mutex mutex_;
    std::atomic<float> master_{1.0f};
    std::atomic<bool> muted_{false};
    int nextVoiceId_ = 1;
    std::unique_ptr<AudioBackend> backend_;
};

// Salida de sonido de cada plataforma (ALSA en Linux, OpenSL ES en Android).
class AudioBackend {
public:
    virtual ~AudioBackend() = default;
    static std::unique_ptr<AudioBackend> create(AudioEngine& engine);
};

}  // namespace nioro
