#include <Windows.h>
#include <TlHelp32.h>
#include <wrl.h>
#include <WebView2.h>
#include <WebView2EnvironmentOptions.h>

#include <cwchar>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

namespace
{
void writeHostStatus(const std::wstring& path, const char* status)
{
    if (path.empty()) return;
    FILE* file = nullptr;
    if (_wfopen_s(&file, path.c_str(), L"wb") == 0 && file != nullptr)
    {
        std::fputs(status, file);
        std::fclose(file);
    }
}

std::string toUtf8(const std::wstring& value)
{
    if (value.empty()) return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, value.data(),
        static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0) return {};
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.data(),
        static_cast<int>(value.size()), result.data(), size, nullptr, nullptr);
    return result;
}

void appendDiagnostic(const std::wstring& path, const std::string& message)
{
    if (path.empty()) return;
    FILE* file = nullptr;
    if (_wfopen_s(&file, path.c_str(), L"ab") == 0 && file != nullptr)
    {
        std::fwrite(message.data(), 1, message.size(), file);
        std::fwrite("\r\n", 1, 2, file);
        std::fflush(file);
        std::fclose(file);
    }
}

struct Host
{
    std::wstring url;
    std::wstring output;
    std::wstring stopPath;
    std::wstring statusPath;
    std::wstring diagnosticPath;
    std::wstring userDataPath;
    DWORD seconds = 0;
    HWND window = nullptr;
    ComPtr<ICoreWebView2Environment> webviewEnvironment;
    ComPtr<ICoreWebView2Controller> controller;
    ComPtr<ICoreWebView2> webview;
    HANDLE captureProcess = nullptr;
    HANDLE captureJob = nullptr;
    DWORD audioTargetPid = 0;
    bool navigationHandled = false;
    bool playbackRequestAttempted = false;
    bool mediaEndSignaled = false;
    bool comInitialized = false;
    HRESULT result = S_OK;

    HRESULT initialize()
    {
        const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        if (FAILED(com))
            return com;
        comInitialized = true;

        window = CreateWindowExW(0, L"STATIC", L"CRAY LDR hidden capture host",
                                 WS_POPUP, 0, 0, 1, 1, nullptr, nullptr,
                                 GetModuleHandleW(nullptr), nullptr);
        if (window == nullptr)
            return HRESULT_FROM_WIN32(GetLastError());

        try
        {
            std::filesystem::create_directories(userDataPath);
        }
        catch (...)
        {
            return E_ACCESSDENIED;
        }

        auto environmentOptions = Microsoft::WRL::Make<CoreWebView2EnvironmentOptions>();
        if (!environmentOptions)
            return E_OUTOFMEMORY;

        const HRESULT argsHr = environmentOptions->put_AdditionalBrowserArguments(
            L"--autoplay-policy=no-user-gesture-required");
        if (FAILED(argsHr))
            return argsHr;

        return CreateCoreWebView2EnvironmentWithOptions(
            nullptr, userDataPath.c_str(), environmentOptions.Get(),
            Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
                [this](HRESULT hr, ICoreWebView2Environment* environment) -> HRESULT
                {
                    if (SUCCEEDED(hr) && environment != nullptr)
                        webviewEnvironment = environment;

                    if (FAILED(hr) || environment == nullptr)
                    {
                        result = FAILED(hr) ? hr : E_POINTER;
                        writeHostStatus(statusPath, "WEBVIEW2_INIT_FAILED");
                        PostQuitMessage(1);
                        return S_OK;
                    }

                    return environment->CreateCoreWebView2Controller(
                        window,
                        Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                            [this](HRESULT controllerHr, ICoreWebView2Controller* created) -> HRESULT
                            {
                                if (FAILED(controllerHr) || created == nullptr)
                                {
                                    result = FAILED(controllerHr) ? controllerHr : E_POINTER;
                                    writeHostStatus(statusPath, "WEBVIEW2_INIT_FAILED");
                                    PostQuitMessage(1);
                                    return S_OK;
                                }

                                controller = created;
                                const HRESULT visibilityHr = controller->put_IsVisible(TRUE);
                                if (FAILED(visibilityHr))
                                {
                                    result = visibilityHr;
                                    PostQuitMessage(1);
                                    return S_OK;
                                }
                                RECT bounds{ 0, 0, 1, 1 };
                                controller->put_Bounds(bounds);

                                HRESULT getHr = controller->get_CoreWebView2(&webview);
                                if (FAILED(getHr))
                                {
                                    result = getHr;
                                    PostQuitMessage(1);
                                    return S_OK;
                                }

                                // WebView2 declares BrowserProcessId as UINT32.
                                UINT32 browserPid = 0;
                                const HRESULT browserPidHr = webview->get_BrowserProcessId(&browserPid);
                                if (FAILED(browserPidHr) || browserPid == 0)
                                {
                                    result = FAILED(browserPidHr) ? browserPidHr : E_FAIL;
                                    appendDiagnostic(diagnosticPath, "BROWSER_PID_UNAVAILABLE");
                                    PostQuitMessage(1);
                                    return S_OK;
                                }
                                audioTargetPid = static_cast<DWORD>(browserPid);
                                appendDiagnostic(diagnosticPath, "WEBVIEW_BROWSER_PID=" + std::to_string(audioTargetPid));

                                webview->add_WebMessageReceived(
                                    Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                                        [this](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT
                                        {
                                            LPWSTR message = nullptr;
                                            if (args != nullptr && SUCCEEDED(args->TryGetWebMessageAsString(&message))
                                                && message != nullptr)
                                            {
                                                const std::wstring received(message);
                                                appendDiagnostic(diagnosticPath, toUtf8(received));
                                                if (received.rfind(L"PLAY_PROMISE_RESOLVED_", 0) == 0)
                                                    logWebViewProcesses();
                                                if (received == L"CRAY_MEDIA_ENDED" && !mediaEndSignaled)
                                                {
                                                    // A page can contain short previews, ads, or auxiliary media.
                                                    // Never terminate the whole capture from a DOM ended event:
                                                    // the user owns the recording boundary and presses STOP.
                                                    mediaEndSignaled = true;
                                                    appendDiagnostic(diagnosticPath, "MEDIA_ENDED_IGNORED_MANUAL_STOP_REQUIRED");
                                                }
                                                CoTaskMemFree(message);
                                            }
                                            return S_OK;
                                        }).Get(), nullptr);

                                webview->add_NavigationCompleted(
                                    Callback<ICoreWebView2NavigationCompletedEventHandler>(
                                        [this](ICoreWebView2*, ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT
                                        {
                                            BOOL success = FALSE;
                                            if (args == nullptr || FAILED(args->get_IsSuccess(&success)) || !success)
                                            {
                                                result = E_FAIL;
                                                writeHostStatus(statusPath, "NAVIGATION_FAILED");
                                                PostQuitMessage(1);
                                                return S_OK;
                                            }

                                            if (!navigationHandled)
                                            {
                                                navigationHandled = true;
                                                logWebViewProcesses();
                                                result = launchCapture();
                                                if (FAILED(result))
                                                    PostQuitMessage(1);
                                                return S_OK;
                                            }
                                            return S_OK;
                                        }).Get(), nullptr);

                                return webview->Navigate(url.c_str());
                            }).Get());
                }).Get());
    }

    void logWebViewProcesses()
    {
        if (!webviewEnvironment)
        {
            appendDiagnostic(diagnosticPath, "WEBVIEW_PROCESS_LIST_UNAVAILABLE_NO_ENV");
            return;
        }

        ComPtr<ICoreWebView2Environment8> environment8;
        HRESULT hr = webviewEnvironment.As(&environment8);
        if (FAILED(hr) || !environment8)
        {
            appendDiagnostic(diagnosticPath, "WEBVIEW_PROCESS_LIST_UNAVAILABLE_" +
                std::to_string(static_cast<unsigned long>(hr)));
            return;
        }

        ComPtr<ICoreWebView2ProcessInfoCollection> processes;
        hr = environment8->GetProcessInfos(&processes);
        if (FAILED(hr) || !processes)
        {
            appendDiagnostic(diagnosticPath, "WEBVIEW_GET_PROCESS_INFOS_FAILED_" +
                std::to_string(static_cast<unsigned long>(hr)));
            return;
        }

        UINT count = 0;
        hr = processes->get_Count(&count);
        if (FAILED(hr))
        {
            appendDiagnostic(diagnosticPath, "WEBVIEW_PROCESS_COUNT_FAILED");
            return;
        }

        // WebView2 may share a user-data folder with other browser processes.
        // Record actual Windows parent PIDs so the process-tree capture target
        // can be verified instead of assuming every listed process is a child.
        std::map<DWORD, DWORD> parentByPid;
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot != INVALID_HANDLE_VALUE)
        {
            PROCESSENTRY32W entry{};
            entry.dwSize = sizeof(entry);
            if (Process32FirstW(snapshot, &entry))
            {
                do { parentByPid[entry.th32ProcessID] = entry.th32ParentProcessID; }
                while (Process32NextW(snapshot, &entry));
            }
            CloseHandle(snapshot);
        }

        appendDiagnostic(diagnosticPath, "WEBVIEW_PROCESS_COUNT=" + std::to_string(count));
        for (UINT index = 0; index < count; ++index)
        {
            ComPtr<ICoreWebView2ProcessInfo> info;
            if (FAILED(processes->GetValueAtIndex(index, &info)) || !info)
                continue;

            INT32 pid = 0;
            COREWEBVIEW2_PROCESS_KIND kind = COREWEBVIEW2_PROCESS_KIND_BROWSER;
            if (FAILED(info->get_ProcessId(&pid)) || FAILED(info->get_Kind(&kind)))
                continue;

            const DWORD processId = pid > 0 ? static_cast<DWORD>(pid) : 0;
            const auto parent = parentByPid.find(processId);
            const DWORD parentPid = parent != parentByPid.end() ? parent->second : 0;
            appendDiagnostic(diagnosticPath, "WEBVIEW_PROCESS_PID=" +
                std::to_string(pid) + "_PARENT=" + std::to_string(parentPid) +
                "_KIND=" + std::to_string(static_cast<unsigned int>(kind)));
        }
    }

    HRESULT launchCapture()
    {
        wchar_t module[MAX_PATH]{};
        const DWORD length = GetModuleFileNameW(nullptr, module, MAX_PATH);
        if (length == 0 || length >= MAX_PATH)
            return HRESULT_FROM_WIN32(GetLastError());

        std::filesystem::path captureExe(module);
        captureExe.replace_filename(L"CrayProcessCapture.exe");
        if (!std::filesystem::exists(captureExe))
        {
            writeHostStatus(statusPath, "HELPER_MISSING");
            return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
        }

        const DWORD captureTargetPid = audioTargetPid != 0 ? audioTargetPid : GetCurrentProcessId();
        std::wstring command = L"\"" + captureExe.wstring() + L"\" --capture " +
            std::to_wstring(captureTargetPid) + L" \"" + output + L"\" " +
            std::to_wstring(seconds) + L" \"" + stopPath + L"\" \"" + statusPath + L"\"";

        captureJob = CreateJobObjectW(nullptr, nullptr);
        if (captureJob != nullptr)
        {
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
            limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
            if (!SetInformationJobObject(captureJob, JobObjectExtendedLimitInformation,
                                         &limits, sizeof(limits)))
            {
                CloseHandle(captureJob);
                captureJob = nullptr;
            }
        }

        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(captureExe.c_str(), command.data(), nullptr, nullptr, FALSE,
                            CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr, captureExe.parent_path().c_str(),
                            &startup, &process))
        {
            if (captureJob != nullptr)
            {
                CloseHandle(captureJob);
                captureJob = nullptr;
            }
            writeHostStatus(statusPath, "CAPTURE_START_FAILED");
            return HRESULT_FROM_WIN32(GetLastError());
        }

        if (captureJob != nullptr && !AssignProcessToJobObject(captureJob, process.hProcess))
        {
            CloseHandle(captureJob);
            captureJob = nullptr;
        }

        if (ResumeThread(process.hThread) == static_cast<DWORD>(-1))
        {
            const HRESULT resumeHr = HRESULT_FROM_WIN32(GetLastError());
            TerminateProcess(process.hProcess, 1);
            CloseHandle(process.hThread);
            CloseHandle(process.hProcess);
            if (captureJob != nullptr)
            {
                CloseHandle(captureJob);
                captureJob = nullptr;
            }
            return resumeHr;
        }

        CloseHandle(process.hThread);
        captureProcess = process.hProcess;
        return S_OK;
    }

    HRESULT requestPagePlayback()
    {
        if (!webview)
            return E_POINTER;

        playbackRequestAttempted = true;
        appendDiagnostic(diagnosticPath, "PLAYBACK_REQUEST_BEGIN");
        return webview->ExecuteScript(
            L"(()=>{const send=s=>window.chrome.webview.postMessage(s);"
            L"const m=[...document.querySelectorAll('audio,video')];"
            L"send('MEDIA_ELEMENTS='+m.length);"
            L"if(!m.length){send('NO_MEDIA_ELEMENTS');return 0;}"
            L"m.forEach(x=>{x.muted=false;x.volume=1;x.preload='auto';});"
            L"const start=()=>{"
            L"const ranked=m.map((x,i)=>({x,i,d:Number.isFinite(x.duration)&&x.duration>0?x.duration:-1}))"
            L".sort((a,b)=>b.d-a.d);"
            L"const chosen=ranked[0];const x=chosen.x;const i=chosen.i;"
            L"send('SELECTED_MEDIA_'+i+'_DURATION_'+x.duration);"
            L"x.addEventListener('playing',()=>send('MEDIA_PLAYING_'+i),{once:true});"
            L"x.addEventListener('error',()=>send('MEDIA_ERROR_'+i+'_code_'+(x.error?x.error.code:0)));"
            L"x.addEventListener('ended',()=>send('CRAY_MEDIA_ENDED'),{once:true});"
            L"const p=x.play();if(p&&p.then)p.then(()=>send('PLAY_PROMISE_RESOLVED_'+i))"
            L".catch(e=>send('PLAY_PROMISE_REJECTED_'+i+'_'+e.name+'_'+e.message));"
            L"};"
            L"let done=false;const ready=()=>{if(done)return;done=true;start();};"
            L"const allMetadataReady=()=>m.every(x=>x.readyState>=1||x.error);"
            L"if(allMetadataReady())ready();"
            L"else{m.forEach(x=>{x.addEventListener('loadedmetadata',()=>{if(allMetadataReady())ready();},{once:true});"
            L"x.addEventListener('error',()=>{if(allMetadataReady())ready();},{once:true});});"
            L"setTimeout(ready,5000);}return m.length;})()",
            Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
                [this](HRESULT scriptResult, LPCWSTR jsonResult) -> HRESULT
                {
                    if (FAILED(scriptResult))
                    {
                        appendDiagnostic(diagnosticPath, "EXECUTE_SCRIPT_FAILED");
                        std::wcerr << L"WebView2 playback request failed: 0x"
                                   << std::hex << static_cast<unsigned long>(scriptResult) << L"\\n";
                    }
                    else if (jsonResult != nullptr)
                    {
                        appendDiagnostic(diagnosticPath, toUtf8(jsonResult));
                    }
                    return S_OK;
                }).Get());
    }

    int pump()
    {
        MSG message{};
        while (true)
        {
            const DWORD handleCount = captureProcess != nullptr ? 1u : 0u;
            const HANDLE* handles = captureProcess != nullptr ? &captureProcess : nullptr;
            const DWORD wait = MsgWaitForMultipleObjectsEx(
                handleCount, handles, 100, QS_ALLINPUT, MWMO_INPUTAVAILABLE);

            if (captureProcess == nullptr && !stopPath.empty()
                && GetFileAttributesW(stopPath.c_str()) != INVALID_FILE_ATTRIBUTES)
            {
                result = HRESULT_FROM_WIN32(ERROR_CANCELLED);
                break;
            }

            if (captureProcess != nullptr && !playbackRequestAttempted)
            {
                std::ifstream statusFile(std::filesystem::path(statusPath), std::ios::binary);
                std::string captureState;
                statusFile >> captureState;
                if (captureState == "CAPTURING" || captureState == "AUDIO_DETECTED")
                {
                    const HRESULT playbackHr = requestPagePlayback();
                    if (FAILED(playbackHr))
                    {
                        appendDiagnostic(diagnosticPath, "EXECUTE_SCRIPT_CALL_FAILED");
                        result = playbackHr;
                        std::ofstream stopFile(std::filesystem::path(stopPath), std::ios::binary);
                        if (stopFile) stopFile << "stop";
                    }
                }
            }

            if (wait == WAIT_TIMEOUT)
                continue;

            if (captureProcess != nullptr && wait == WAIT_OBJECT_0)
            {
                DWORD exitCode = 1;
                if (!GetExitCodeProcess(captureProcess, &exitCode))
                    result = HRESULT_FROM_WIN32(GetLastError());
                else
                    result = exitCode == 0 ? S_OK : E_FAIL;

                CloseHandle(captureProcess);
                captureProcess = nullptr;
                break;
            }

            if (wait == WAIT_FAILED)
            {
                result = HRESULT_FROM_WIN32(GetLastError());
                break;
            }

            if (wait == WAIT_OBJECT_0 + handleCount)
            {
                while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
                {
                    if (message.message == WM_QUIT)
                        return FAILED(result) ? 1 : 0;
                    TranslateMessage(&message);
                    DispatchMessageW(&message);
                }
            }

            if (captureProcess == nullptr && navigationHandled && FAILED(result))
                break;
        }

        return SUCCEEDED(result) ? 0 : 1;
    }

    void shutdown()
    {
        if (captureProcess != nullptr)
        {
            TerminateProcess(captureProcess, 1);
            CloseHandle(captureProcess);
            captureProcess = nullptr;
        }
        if (controller)
            controller->Close();
        webview.Reset();
        controller.Reset();
        if (window != nullptr)
            DestroyWindow(window);
        if (captureJob != nullptr)
        {
            CloseHandle(captureJob);
            captureJob = nullptr;
        }
        if (comInitialized)
            CoUninitialize();
    }
};
}

int wmain(int argc, wchar_t** argv)
{
    if (argc != 6)
    {
        std::wcerr << L"Usage: CrayWebCaptureHost.exe <http-url> <output.wav> <seconds> <stop.flag> <status.txt>\n";
        return 2;
    }

    Host host;
    host.url = argv[1];
    host.output = argv[2];
    host.stopPath = argv[4];
    host.statusPath = argv[5];
    host.diagnosticPath = host.statusPath + L".webview.log";
    DeleteFileW(host.diagnosticPath.c_str());
    wchar_t localAppData[MAX_PATH]{};
    const DWORD localAppDataLength = GetEnvironmentVariableW(L"LOCALAPPDATA", localAppData, MAX_PATH);
    if (localAppDataLength == 0 || localAppDataLength >= MAX_PATH)
        return 1;
    host.userDataPath = (std::filesystem::path(localAppData) / L"CRAY LDR" / L"Sample Grabber" / L"WebView2").wstring();
    wchar_t* end = nullptr;
    const auto duration = std::wcstoul(argv[3], &end, 10);
    if (host.url.rfind(L"https://", 0) != 0 && host.url.rfind(L"http://", 0) != 0)
    {
        std::wcerr << L"Only HTTP and HTTPS URLs are accepted.\n";
        return 2;
    }
    if (end == argv[3] || *end != L'\0' || duration == 0 || duration > 3600)
    {
        std::wcerr << L"Duration must be between 1 and 3600 seconds.\n";
        return 2;
    }
    host.seconds = static_cast<DWORD>(duration);

    const HRESULT hr = host.initialize();
    if (FAILED(hr))
    {
        std::wcerr << L"WebView2 initialization failed: 0x" << std::hex
                   << static_cast<unsigned long>(hr) << L"\n";
        writeHostStatus(host.statusPath, "WEBVIEW2_INIT_FAILED");
        host.shutdown();
        return 1;
    }

    const int exitCode = host.pump();
    host.shutdown();
    return exitCode;
}
