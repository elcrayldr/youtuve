#include <Windows.h>
#include <audioclient.h>
#include <audioclientactivationparams.h>
#include <mmdeviceapi.h>
#include <propidl.h>
#include <functiondiscoverykeys_devpkey.h>
#include <wrl/client.h>
#include <wrl/implements.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <iostream>
#include <string>
#include <vector>

using Microsoft::WRL::ComPtr;
using Microsoft::WRL::Make;
using Microsoft::WRL::RuntimeClass;
using Microsoft::WRL::RuntimeClassFlags;
using Microsoft::WRL::ClassicCom;
using Microsoft::WRL::FtmBase;

namespace
{
constexpr DWORD kSampleRate = 48000;
constexpr WORD kChannels = 2;
constexpr WORD kBitsPerSample = 16;
constexpr DWORD kBytesPerSecond = kSampleRate * kChannels * (kBitsPerSample / 8);
constexpr WORD kBlockAlign = kChannels * (kBitsPerSample / 8);

void appendAudioDiagnostic(const std::wstring& statusPath, const std::wstring& line)
{
    if (statusPath.empty()) return;
    const auto path = statusPath + L".audio.log";
    FILE* file = nullptr;
    if (_wfopen_s(&file, path.c_str(), L"ab") == 0 && file != nullptr)
    {
        std::fwprintf(file, L"%s\r\n", line.c_str());
        std::fclose(file);
    }
}

std::wstring hexHr(HRESULT hr)
{
    wchar_t buffer[32]{};
    swprintf_s(buffer, L"HRESULT=0x%08X", static_cast<unsigned int>(hr));
    return buffer;
}

void logRenderEndpoints(const std::wstring& statusPath)
{
    ComPtr<IMMDeviceEnumerator> enumerator;
    HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                  IID_PPV_ARGS(&enumerator));
    appendAudioDiagnostic(statusPath, L"MMDEVICE_ENUMERATOR " + hexHr(hr));
    if (FAILED(hr) || !enumerator) return;

    ComPtr<IMMDeviceCollection> devices;
    hr = enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &devices);
    appendAudioDiagnostic(statusPath, L"ACTIVE_RENDER_ENUM " + hexHr(hr));
    if (SUCCEEDED(hr) && devices)
    {
        UINT count = 0;
        devices->GetCount(&count);
        appendAudioDiagnostic(statusPath, L"ACTIVE_RENDER_COUNT=" + std::to_wstring(count));
        for (UINT i = 0; i < count; ++i)
        {
            ComPtr<IMMDevice> device;
            if (FAILED(devices->Item(i, &device)) || !device) continue;
            LPWSTR id = nullptr;
            if (SUCCEEDED(device->GetId(&id)) && id)
            {
                appendAudioDiagnostic(statusPath, L"ACTIVE_RENDER_ID=" + std::wstring(id));
                CoTaskMemFree(id);
            }
        }
    }

    ComPtr<IMMDevice> defaultDevice;
    hr = enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &defaultDevice);
    appendAudioDiagnostic(statusPath, L"DEFAULT_RENDER " + hexHr(hr));
    if (SUCCEEDED(hr) && defaultDevice)
    {
        DWORD state = 0;
        const HRESULT stateHr = defaultDevice->GetState(&state);
        appendAudioDiagnostic(statusPath, L"DEFAULT_RENDER_STATE=" +
            std::to_wstring(state) + L" " + hexHr(stateHr));
    }
}

void writeStatus(const std::wstring& path, const wchar_t* status)
{
    if (path.empty()) return;
    FILE* file = nullptr;
    if (_wfopen_s(&file, path.c_str(), L"wb") == 0 && file != nullptr)
    {
        // Status tokens are ASCII so JUCE can read this file as UTF-8/ANSI text.
        for (const wchar_t* character = status; *character != L'\0'; ++character)
            std::fputc(static_cast<unsigned char>(*character), file);
        std::fclose(file);
    }
}

void writeU32(FILE* file, std::uint32_t value)
{
    const unsigned char bytes[4] = {
        static_cast<unsigned char>(value),
        static_cast<unsigned char>(value >> 8),
        static_cast<unsigned char>(value >> 16),
        static_cast<unsigned char>(value >> 24)
    };
    std::fwrite(bytes, 1, sizeof(bytes), file);
}

void writeU16(FILE* file, std::uint16_t value)
{
    const unsigned char bytes[2] = {
        static_cast<unsigned char>(value),
        static_cast<unsigned char>(value >> 8)
    };
    std::fwrite(bytes, 1, sizeof(bytes), file);
}

bool writeWaveHeader(FILE* file, std::uint32_t dataBytes)
{
    if (std::fseek(file, 0, SEEK_SET) != 0)
        return false;
    std::fwrite("RIFF", 1, 4, file);
    writeU32(file, dataBytes + 36);
    std::fwrite("WAVEfmt ", 1, 8, file);
    writeU32(file, 16);
    writeU16(file, WAVE_FORMAT_PCM);
    writeU16(file, kChannels);
    writeU32(file, kSampleRate);
    writeU32(file, kBytesPerSecond);
    writeU16(file, kBlockAlign);
    writeU16(file, kBitsPerSample);
    std::fwrite("data", 1, 4, file);
    writeU32(file, dataBytes);
    return std::fflush(file) == 0;
}

class ActivationHandler final :
    public RuntimeClass<RuntimeClassFlags<ClassicCom>, FtmBase, IActivateAudioInterfaceCompletionHandler>
{
public:
    explicit ActivationHandler(HANDLE completed) : completed_(completed) {}
    ~ActivationHandler() { if (completed_ != nullptr) CloseHandle(completed_); }

    STDMETHODIMP ActivateCompleted(IActivateAudioInterfaceAsyncOperation* operation) override
    {
        if (operation == nullptr)
            result_ = E_POINTER;
        else
        {
            ComPtr<IUnknown> activated;
            result_ = operation->GetActivateResult(&activationStatus_, &activated);
            if (SUCCEEDED(result_))
                result_ = activated.As(&audioClient_);
            if (SUCCEEDED(result_) && FAILED(activationStatus_))
                result_ = activationStatus_;
        }
        SetEvent(completed_);
        return S_OK;
    }

    HRESULT result() const noexcept { return result_; }
    ComPtr<IAudioClient> audioClient() const noexcept { return audioClient_; }

private:
    HANDLE completed_ = nullptr;
    HRESULT result_ = E_PENDING;
    HRESULT activationStatus_ = E_PENDING;
    ComPtr<IAudioClient> audioClient_;
};

class ProcessLoopbackCapture
{
public:
    HRESULT run(DWORD targetPid, const std::wstring& outputPath, DWORD durationSeconds,
                const std::wstring& stopPath, const std::wstring& statusPath)
    {
        const HRESULT comHr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        if (FAILED(comHr) && comHr != RPC_E_CHANGED_MODE)
            return comHr;
        const bool uninitializeCom = SUCCEEDED(comHr);

        HANDLE activationEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (activationEvent == nullptr)
        {
            if (uninitializeCom) CoUninitialize();
            return HRESULT_FROM_WIN32(GetLastError());
        }

        HANDLE handlerEvent = nullptr;
        if (!DuplicateHandle(GetCurrentProcess(), activationEvent, GetCurrentProcess(),
                             &handlerEvent, 0, FALSE, DUPLICATE_SAME_ACCESS))
        {
            const HRESULT duplicateHr = HRESULT_FROM_WIN32(GetLastError());
            CloseHandle(activationEvent);
            if (uninitializeCom) CoUninitialize();
            return duplicateHr;
        }

        auto handler = Make<ActivationHandler>(handlerEvent);
        if (!handler)
        {
            CloseHandle(handlerEvent);
            CloseHandle(activationEvent);
            if (uninitializeCom) CoUninitialize();
            return E_OUTOFMEMORY;
        }

        appendAudioDiagnostic(statusPath, L"TARGET_PID=" + std::to_wstring(targetPid));
        logRenderEndpoints(statusPath);

        AUDIOCLIENT_ACTIVATION_PARAMS activation{};
        activation.ActivationType = AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK;
        activation.ProcessLoopbackParams.TargetProcessId = targetPid;
        activation.ProcessLoopbackParams.ProcessLoopbackMode =
            PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE;

        PROPVARIANT activationProperty;
        PropVariantInit(&activationProperty);
        activationProperty.vt = VT_BLOB;
        activationProperty.blob.cbSize = sizeof(activation);
        activationProperty.blob.pBlobData = reinterpret_cast<BYTE*>(&activation);

        ComPtr<IActivateAudioInterfaceAsyncOperation> activationOperation;
        HRESULT hr = ActivateAudioInterfaceAsync(
            VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK,
            __uuidof(IAudioClient),
            &activationProperty,
            handler.Get(),
            &activationOperation);

        if (SUCCEEDED(hr))
        {
            DWORD wait = WAIT_TIMEOUT;
            const ULONGLONG activationDeadline = GetTickCount64() + 15000ull;
            bool stopRequestedDuringActivation = false;
            while (wait == WAIT_TIMEOUT && GetTickCount64() < activationDeadline)
            {
                if (!stopPath.empty()
                    && GetFileAttributesW(stopPath.c_str()) != INVALID_FILE_ATTRIBUTES)
                {
                    stopRequestedDuringActivation = true;
                    break;
                }
                wait = WaitForSingleObject(activationEvent, 100);
            }
            if (stopRequestedDuringActivation)
                hr = HRESULT_FROM_WIN32(ERROR_CANCELLED);
            else if (wait != WAIT_OBJECT_0)
                hr = wait == WAIT_TIMEOUT ? HRESULT_FROM_WIN32(ERROR_TIMEOUT)
                                          : HRESULT_FROM_WIN32(GetLastError());
            else
                hr = handler->result();
        }

        ComPtr<IAudioClient> audioClient;
        if (SUCCEEDED(hr))
            audioClient = handler->audioClient();

        CloseHandle(activationEvent);
        if (FAILED(hr) || !audioClient)
        {
            if (uninitializeCom) CoUninitialize();
            return FAILED(hr) ? hr : E_NOINTERFACE;
        }

        WAVEFORMATEX format{};
        format.wFormatTag = WAVE_FORMAT_PCM;
        format.nChannels = kChannels;
        format.nSamplesPerSec = kSampleRate;
        format.wBitsPerSample = kBitsPerSample;
        format.nBlockAlign = kBlockAlign;
        format.nAvgBytesPerSec = kBytesPerSecond;

        HANDLE sampleEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (sampleEvent == nullptr)
        {
            if (uninitializeCom) CoUninitialize();
            return HRESULT_FROM_WIN32(GetLastError());
        }

        hr = audioClient->Initialize(
            AUDCLNT_SHAREMODE_SHARED,
            AUDCLNT_STREAMFLAGS_LOOPBACK |
                AUDCLNT_STREAMFLAGS_EVENTCALLBACK |
                AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM,
            0, 0, &format, nullptr);

        ComPtr<IAudioCaptureClient> captureClient;
        appendAudioDiagnostic(statusPath, L"INITIALIZE_AUDIOCLIENT " + hexHr(hr));
        if (SUCCEEDED(hr))
            hr = audioClient->SetEventHandle(sampleEvent);
        appendAudioDiagnostic(statusPath, L"SET_EVENT_HANDLE " + hexHr(hr));

        if (SUCCEEDED(hr))
            hr = audioClient->GetService(IID_PPV_ARGS(&captureClient));
        appendAudioDiagnostic(statusPath, L"GET_CAPTURE_SERVICE " + hexHr(hr));

        FILE* output = nullptr;
        if (SUCCEEDED(hr))
        {
            _wfopen_s(&output, outputPath.c_str(), L"wb+");
            if (output == nullptr)
                hr = HRESULT_FROM_WIN32(ERROR_ACCESS_DENIED);
            else if (!writeWaveHeader(output, 0))
                hr = HRESULT_FROM_WIN32(ERROR_WRITE_FAULT);
        }

        appendAudioDiagnostic(statusPath, L"INITIALIZE_AUDIOCLIENT " + hexHr(hr));
        if (SUCCEEDED(hr))
            hr = audioClient->SetEventHandle(sampleEvent);
        appendAudioDiagnostic(statusPath, L"SET_EVENT_HANDLE " + hexHr(hr));

        if (SUCCEEDED(hr))
            hr = audioClient->GetService(IID_PPV_ARGS(&captureClient));
        appendAudioDiagnostic(statusPath, L"GET_CAPTURE_SERVICE " + hexHr(hr));

        if (SUCCEEDED(hr))
            hr = audioClient->Start();
        appendAudioDiagnostic(statusPath, L"AUDIOCLIENT_START " + hexHr(hr));

        if (SUCCEEDED(hr))
        {
            std::cout << "CAPTURING pid=" << targetPid
                      << " duration=" << durationSeconds << "s\n";
            const ULONGLONG deadline = GetTickCount64() +
                static_cast<ULONGLONG>(durationSeconds) * 1000ull;
            std::uint64_t totalBytes = 0;
            bool captureFailed = false;
            bool nonSilentAudioDetected = false;
            std::uint64_t packetCount = 0;
            std::uint64_t silentPacketCount = 0;
            std::int16_t peakSample = 0;
            writeStatus(statusPath, L"CAPTURING");

            while (GetTickCount64() < deadline)
            {
                if (!stopPath.empty() && GetFileAttributesW(stopPath.c_str()) != INVALID_FILE_ATTRIBUTES)
                    break;
                const auto now = GetTickCount64();
                const DWORD remaining = static_cast<DWORD>(
                    std::min<ULONGLONG>(100, deadline > now ? deadline - now : 0));
                const DWORD wait = WaitForSingleObject(sampleEvent, remaining);
                if (wait == WAIT_TIMEOUT)
                    continue;
                if (wait != WAIT_OBJECT_0)
                {
                    hr = HRESULT_FROM_WIN32(GetLastError());
                    captureFailed = true;
                    break;
                }

                UINT32 packetFrames = 0;
                hr = captureClient->GetNextPacketSize(&packetFrames);
                if (FAILED(hr))
                {
                    captureFailed = true;
                    break;
                }

                while (packetFrames > 0)
                {
                    BYTE* data = nullptr;
                    UINT32 frames = 0;
                    DWORD flags = 0;
                    hr = captureClient->GetBuffer(&data, &frames, &flags, nullptr, nullptr);
                    if (FAILED(hr))
                    {
                        captureFailed = true;
                        break;
                    }

                    ++packetCount;
                    if ((flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0) ++silentPacketCount;
                    const std::uint64_t bytes64 =
                        static_cast<std::uint64_t>(frames) * kBlockAlign;
                    if (bytes64 > 0xFFFFFFFFull - totalBytes)
                    {
                        captureClient->ReleaseBuffer(frames);
                        hr = HRESULT_FROM_WIN32(ERROR_FILE_TOO_LARGE);
                        captureFailed = true;
                        break;
                    }

                    const auto bytes = static_cast<std::size_t>(bytes64);
                    if ((flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0)
                    {
                        static const std::vector<BYTE> silence(65536, 0);
                        std::size_t left = bytes;
                        while (left > 0)
                        {
                            const auto chunk = std::min(left, silence.size());
                            if (std::fwrite(silence.data(), 1, chunk, output) != chunk)
                            {
                                hr = HRESULT_FROM_WIN32(ERROR_WRITE_FAULT);
                                captureFailed = true;
                                break;
                            }
                            left -= chunk;
                        }
                    }
                    else if (bytes > 0)
                    {
                        if (std::fwrite(data, 1, bytes, output) != bytes)
                        {
                            hr = HRESULT_FROM_WIN32(ERROR_WRITE_FAULT);
                            captureFailed = true;
                        }
                        else
                        {
                            const auto* samples = reinterpret_cast<const std::int16_t*>(data);
                            const auto sampleCount = bytes / sizeof(std::int16_t);
                            for (std::size_t sample = 0; sample < sampleCount; ++sample)
                            {
                                const auto magnitude = std::abs(static_cast<int>(samples[sample]));
                                if (magnitude > peakSample) peakSample = static_cast<std::int16_t>(
                                    std::min(magnitude, 32767));
                                if (!nonSilentAudioDetected && magnitude >= 2)
                                {
                                    nonSilentAudioDetected = true;
                                    writeStatus(statusPath, L"AUDIO_DETECTED");
                                }
                            }
                        }
                    }

                    captureClient->ReleaseBuffer(frames);
                    if (captureFailed)
                        break;

                    totalBytes += bytes64;
                    hr = captureClient->GetNextPacketSize(&packetFrames);
                    if (FAILED(hr))
                    {
                        captureFailed = true;
                        break;
                    }
                }

                if (captureFailed)
                    break;
            }

            audioClient->Stop();
            appendAudioDiagnostic(statusPath, L"PACKETS=" + std::to_wstring(packetCount) +
                L" SILENT_PACKETS=" + std::to_wstring(silentPacketCount) +
                L" PEAK_PCM16=" + std::to_wstring(peakSample) +
                L" TOTAL_BYTES=" + std::to_wstring(totalBytes));
            if (!captureFailed)
                hr = nonSilentAudioDetected ? S_OK : HRESULT_FROM_WIN32(ERROR_NO_DATA);

            if (output != nullptr)
            {
                if (totalBytes <= 0xFFFFFFFFull
                    && !writeWaveHeader(output, static_cast<std::uint32_t>(totalBytes)))
                    hr = HRESULT_FROM_WIN32(ERROR_WRITE_FAULT);
                std::fclose(output);
                output = nullptr;
            }

            writeStatus(statusPath, SUCCEEDED(hr) ? L"COMPLETE" :
                (hr == HRESULT_FROM_WIN32(ERROR_NO_DATA) ? L"NO_AUDIO" : L"ERROR"));
            if (SUCCEEDED(hr))
                std::cout << "CAPTURE_COMPLETE bytes=" << totalBytes << "\n";
        }

        if (output != nullptr)
            std::fclose(output);
        CloseHandle(sampleEvent);
        if (uninitializeCom)
            CoUninitialize();
        return hr;
    }
};
}

int wmain(int argc, wchar_t* argv[])
{
    if (argc != 7 || std::wcscmp(argv[1], L"--capture") != 0)
    {
        std::wcerr << L"Usage: CrayProcessCapture.exe --capture <PID> <output.wav> <seconds> <stop.flag> <status.txt>\n";
        return 2;
    }

    wchar_t* pidEnd = nullptr;
    wchar_t* durationEnd = nullptr;
    const auto pidValue = std::wcstoul(argv[2], &pidEnd, 10);
    const auto durationValue = std::wcstoul(argv[4], &durationEnd, 10);
    if (pidEnd == argv[2] || *pidEnd != L'\0' || pidValue == 0 ||
        durationEnd == argv[4] || *durationEnd != L'\0' ||
        durationValue == 0 || durationValue > 3600)
    {
        std::wcerr << L"Invalid PID or duration. Duration must be 1..3600 seconds.\n";
        return 2;
    }

    ProcessLoopbackCapture capture;
    const HRESULT hr = capture.run(static_cast<DWORD>(pidValue), argv[3],
                                   static_cast<DWORD>(durationValue), argv[5], argv[6]);
    if (FAILED(hr))
    {
        if (hr == HRESULT_FROM_WIN32(ERROR_CANCELLED))
            writeStatus(argv[6], L"STOPPED");
        else if (hr == HRESULT_FROM_WIN32(ERROR_NO_DATA))
            writeStatus(argv[6], L"NO_AUDIO");
        else
        {
            wchar_t diagnostic[32]{};
            swprintf_s(diagnostic, L"ERROR_%08X", static_cast<unsigned int>(hr));
            writeStatus(argv[6], diagnostic);
        }
        std::wcerr << L"Process loopback capture failed: 0x"
                   << std::hex << static_cast<unsigned long>(hr) << L"\n";
        return 1;
    }
    return 0;
}
