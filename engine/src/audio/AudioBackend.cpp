// Salida de sonido por plataforma:
//  - Android: OpenSL ES (parte del sistema Android, sin librerias extra).
//  - Linux: ALSA (el sistema de sonido del kernel Linux).
//  - Otras: sin sonido (el juego funciona igual).
#include <atomic>
#include <thread>
#include <vector>

#include "nioro/audio/Audio.h"
#include "nioro/core/Log.h"

#if defined(__ANDROID__)
#include <SLES/OpenSLES.h>
#include <SLES/OpenSLES_Android.h>
#elif defined(NIORO_HAS_ALSA)
#include <alsa/asoundlib.h>
#endif

namespace nioro {

namespace {
constexpr int kFrames = 512;

inline int16_t toS16(float v) {
    v = v < -1.0f ? -1.0f : (v > 1.0f ? 1.0f : v);
    return static_cast<int16_t>(v * 32767.0f);
}

#if defined(__ANDROID__)
class OpenSLBackend : public AudioBackend {
public:
    explicit OpenSLBackend(AudioEngine& e) : engine_(e), mixBuf_(kFrames * 2) {
        for (auto& b : buffers_) b.resize(kFrames * 2);
    }
    ~OpenSLBackend() override {
        if (playerObj_) (*playerObj_)->Destroy(playerObj_);
        if (mixObj_) (*mixObj_)->Destroy(mixObj_);
        if (engineObj_) (*engineObj_)->Destroy(engineObj_);
    }

    bool open() {
        if (slCreateEngine(&engineObj_, 0, nullptr, 0, nullptr, nullptr) != SL_RESULT_SUCCESS) return false;
        if ((*engineObj_)->Realize(engineObj_, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS) return false;
        if ((*engineObj_)->GetInterface(engineObj_, SL_IID_ENGINE, &engineItf_) != SL_RESULT_SUCCESS) return false;
        if ((*engineItf_)->CreateOutputMix(engineItf_, &mixObj_, 0, nullptr, nullptr) != SL_RESULT_SUCCESS) return false;
        if ((*mixObj_)->Realize(mixObj_, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS) return false;

        SLDataLocator_AndroidSimpleBufferQueue loc = {SL_DATALOCATOR_ANDROIDSIMPLEBUFFERQUEUE, 2};
        SLDataFormat_PCM fmt = {SL_DATAFORMAT_PCM, 2, SL_SAMPLINGRATE_44_1, SL_PCMSAMPLEFORMAT_FIXED_16,
                                SL_PCMSAMPLEFORMAT_FIXED_16, SL_SPEAKER_FRONT_LEFT | SL_SPEAKER_FRONT_RIGHT,
                                SL_BYTEORDER_LITTLEENDIAN};
        SLDataSource src = {&loc, &fmt};
        SLDataLocator_OutputMix outLoc = {SL_DATALOCATOR_OUTPUTMIX, mixObj_};
        SLDataSink sink = {&outLoc, nullptr};
        const SLInterfaceID ids[1] = {SL_IID_ANDROIDSIMPLEBUFFERQUEUE};
        const SLboolean req[1] = {SL_BOOLEAN_TRUE};
        if ((*engineItf_)->CreateAudioPlayer(engineItf_, &playerObj_, &src, &sink, 1, ids, req) != SL_RESULT_SUCCESS)
            return false;
        if ((*playerObj_)->Realize(playerObj_, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS) return false;
        if ((*playerObj_)->GetInterface(playerObj_, SL_IID_PLAY, &play_) != SL_RESULT_SUCCESS) return false;
        if ((*playerObj_)->GetInterface(playerObj_, SL_IID_ANDROIDSIMPLEBUFFERQUEUE, &queue_) != SL_RESULT_SUCCESS)
            return false;
        if ((*queue_)->RegisterCallback(queue_, &OpenSLBackend::callback, this) != SL_RESULT_SUCCESS) return false;
        if ((*play_)->SetPlayState(play_, SL_PLAYSTATE_PLAYING) != SL_RESULT_SUCCESS) return false;
        enqueue();
        enqueue();
        return true;
    }

private:
    static void callback(SLAndroidSimpleBufferQueueItf, void* ctx) { static_cast<OpenSLBackend*>(ctx)->enqueue(); }

    void enqueue() {
        engine_.mix(mixBuf_.data(), kFrames);
        auto& b = buffers_[current_];
        for (int i = 0; i < kFrames * 2; ++i) b[i] = toS16(mixBuf_[i]);
        (*queue_)->Enqueue(queue_, b.data(), static_cast<SLuint32>(b.size() * sizeof(int16_t)));
        current_ ^= 1;
    }

    AudioEngine& engine_;
    SLObjectItf engineObj_ = nullptr, mixObj_ = nullptr, playerObj_ = nullptr;
    SLEngineItf engineItf_ = nullptr;
    SLPlayItf play_ = nullptr;
    SLAndroidSimpleBufferQueueItf queue_ = nullptr;
    std::vector<float> mixBuf_;
    std::vector<int16_t> buffers_[2];
    int current_ = 0;
};
#elif defined(NIORO_HAS_ALSA)
class AlsaBackend : public AudioBackend {
public:
    explicit AlsaBackend(AudioEngine& e) : engine_(e) {}
    ~AlsaBackend() override {
        running_ = false;
        if (thread_.joinable()) thread_.join();
        if (pcm_) snd_pcm_close(pcm_);
    }

    bool open() {
        if (snd_pcm_open(&pcm_, "default", SND_PCM_STREAM_PLAYBACK, 0) < 0) {
            pcm_ = nullptr;
            return false;
        }
        if (snd_pcm_set_params(pcm_, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED, 2, kSampleRate, 1,
                               60000) < 0)
            return false;
        running_ = true;
        thread_ = std::thread([this] { loop(); });
        return true;
    }

private:
    void loop() {
        std::vector<float> mixBuf(kFrames * 2);
        std::vector<int16_t> out(kFrames * 2);
        while (running_) {
            engine_.mix(mixBuf.data(), kFrames);
            for (int i = 0; i < kFrames * 2; ++i) out[i] = toS16(mixBuf[i]);
            snd_pcm_sframes_t n = snd_pcm_writei(pcm_, out.data(), kFrames);
            if (n < 0) n = snd_pcm_recover(pcm_, static_cast<int>(n), 1);
            if (n < 0) break;
        }
    }

    AudioEngine& engine_;
    snd_pcm_t* pcm_ = nullptr;
    std::atomic<bool> running_{false};
    std::thread thread_;
};
#endif
}  // namespace

std::unique_ptr<AudioBackend> AudioBackend::create(AudioEngine& engine) {
#if defined(__ANDROID__)
    auto b = std::make_unique<OpenSLBackend>(engine);
    if (b->open()) return b;
    NIORO_WARN("Audio: no se pudo abrir OpenSL ES");
#elif defined(NIORO_HAS_ALSA)
    auto b = std::make_unique<AlsaBackend>(engine);
    if (b->open()) return b;
    NIORO_WARN("Audio: no hay salida de sonido (ALSA); el juego sigue sin sonido");
#else
    (void)engine;
    NIORO_WARN("Audio: esta plataforma aun no tiene salida de sonido");
#endif
    return nullptr;
}

}  // namespace nioro
