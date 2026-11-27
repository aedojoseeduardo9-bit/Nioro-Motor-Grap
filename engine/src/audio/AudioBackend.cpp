// Salida de sonido por plataforma:
//  - Android: OpenSL ES (parte del sistema Android, sin librerias extra).
//  - Windows: WinMM (waveOut, incluido en todas las versiones de Windows).
//  - macOS: CoreAudio (AudioQueue).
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
#elif defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#elif defined(__APPLE__)
#include <AudioToolbox/AudioToolbox.h>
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
#elif defined(_WIN32)
class WinMMBackend : public AudioBackend {
public:
    explicit WinMMBackend(AudioEngine& e) : engine_(e) {}
    ~WinMMBackend() override {
        running_ = false;
        if (event_) SetEvent(event_);
        if (thread_.joinable()) thread_.join();
        if (wave_) {
            waveOutReset(wave_);
            for (int i = 0; i < kBuffers; ++i) waveOutUnprepareHeader(wave_, &headers_[i], sizeof(WAVEHDR));
            waveOutClose(wave_);
        }
        if (event_) CloseHandle(event_);
    }

    bool open() {
        event_ = CreateEventA(nullptr, FALSE, FALSE, nullptr);
        WAVEFORMATEX fmt{};
        fmt.wFormatTag = WAVE_FORMAT_PCM;
        fmt.nChannels = 2;
        fmt.nSamplesPerSec = kSampleRate;
        fmt.wBitsPerSample = 16;
        fmt.nBlockAlign = 4;
        fmt.nAvgBytesPerSec = kSampleRate * 4;
        if (waveOutOpen(&wave_, WAVE_MAPPER, &fmt, reinterpret_cast<DWORD_PTR>(event_), 0, CALLBACK_EVENT) !=
            MMSYSERR_NOERROR) {
            wave_ = nullptr;
            return false;
        }
        for (int i = 0; i < kBuffers; ++i) {
            data_[i].assign(kFrames * 2, 0);
            headers_[i] = WAVEHDR{};
            headers_[i].lpData = reinterpret_cast<LPSTR>(data_[i].data());
            headers_[i].dwBufferLength = static_cast<DWORD>(kFrames * 4);
            waveOutPrepareHeader(wave_, &headers_[i], sizeof(WAVEHDR));
            headers_[i].dwFlags |= WHDR_DONE;  // libre para llenar
        }
        running_ = true;
        thread_ = std::thread([this] { loop(); });
        return true;
    }

private:
    static constexpr int kBuffers = 4;
    void loop() {
        std::vector<float> mix(kFrames * 2);
        while (running_) {
            for (int i = 0; i < kBuffers; ++i) {
                if (!(headers_[i].dwFlags & WHDR_DONE)) continue;
                engine_.mix(mix.data(), kFrames);
                for (int k = 0; k < kFrames * 2; ++k) data_[i][k] = toS16(mix[k]);
                headers_[i].dwFlags &= ~WHDR_DONE;
                waveOutWrite(wave_, &headers_[i], sizeof(WAVEHDR));
            }
            WaitForSingleObject(event_, 20);
        }
    }

    AudioEngine& engine_;
    HWAVEOUT wave_ = nullptr;
    HANDLE event_ = nullptr;
    WAVEHDR headers_[kBuffers]{};
    std::vector<int16_t> data_[kBuffers];
    std::atomic<bool> running_{false};
    std::thread thread_;
};
#elif defined(__APPLE__)
class CoreAudioBackend : public AudioBackend {
public:
    explicit CoreAudioBackend(AudioEngine& e) : engine_(e), mix_(kFrames * 2) {}
    ~CoreAudioBackend() override {
        if (queue_) {
            AudioQueueStop(queue_, true);
            AudioQueueDispose(queue_, true);
        }
    }

    bool open() {
        AudioStreamBasicDescription fmt{};
        fmt.mSampleRate = kSampleRate;
        fmt.mFormatID = kAudioFormatLinearPCM;
        fmt.mFormatFlags = kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked;
        fmt.mBytesPerPacket = 4;
        fmt.mFramesPerPacket = 1;
        fmt.mBytesPerFrame = 4;
        fmt.mChannelsPerFrame = 2;
        fmt.mBitsPerChannel = 16;
        if (AudioQueueNewOutput(&fmt, &CoreAudioBackend::callback, this, nullptr, nullptr, 0, &queue_) != noErr) {
            queue_ = nullptr;
            return false;
        }
        for (int i = 0; i < 3; ++i) {
            AudioQueueBufferRef buf = nullptr;
            if (AudioQueueAllocateBuffer(queue_, kFrames * 4, &buf) != noErr) return false;
            fill(buf);
            AudioQueueEnqueueBuffer(queue_, buf, 0, nullptr);
        }
        return AudioQueueStart(queue_, nullptr) == noErr;
    }

private:
    static void callback(void* user, AudioQueueRef q, AudioQueueBufferRef buf) {
        auto* self = static_cast<CoreAudioBackend*>(user);
        self->fill(buf);
        AudioQueueEnqueueBuffer(q, buf, 0, nullptr);
    }
    void fill(AudioQueueBufferRef buf) {
        engine_.mix(mix_.data(), kFrames);
        auto* out = static_cast<int16_t*>(buf->mAudioData);
        for (int i = 0; i < kFrames * 2; ++i) out[i] = toS16(mix_[i]);
        buf->mAudioDataByteSize = kFrames * 4;
    }

    AudioEngine& engine_;
    AudioQueueRef queue_ = nullptr;
    std::vector<float> mix_;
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

    static void silencio(const char*, int, const char*, int, const char*, ...) {}

    bool open() {
        snd_lib_error_set_handler(&AlsaBackend::silencio);  // sin mensajes si no hay tarjeta de sonido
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
#elif defined(_WIN32)
    auto b = std::make_unique<WinMMBackend>(engine);
    if (b->open()) return b;
    NIORO_WARN("Audio: no se pudo abrir la salida de sonido de Windows");
#elif defined(__APPLE__)
    auto b = std::make_unique<CoreAudioBackend>(engine);
    if (b->open()) return b;
    NIORO_WARN("Audio: no se pudo abrir CoreAudio");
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
