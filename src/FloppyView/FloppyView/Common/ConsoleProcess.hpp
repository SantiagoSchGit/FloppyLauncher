#pragma once
#include <filesystem>
#include <string>
#include <windows.h>

namespace ConsoleProcess
{
    namespace fs = std::filesystem;
    struct Handle
    {
        HANDLE value = nullptr;
        ~Handle() { if (value && value != INVALID_HANDLE_VALUE) CloseHandle(value); }
        Handle() = default;
        Handle(const Handle&) = delete;
        Handle& operator=(const Handle&) = delete;
    };

    // Sin shell. Solo las consultas JSON redirigen stdout. Las credenciales se ingresan en la consola de la herramienta.
    inline bool run(const fs::path& exe, const std::wstring& args, std::string* output = nullptr)
    {
        if (exe.empty()) return false;
        std::wstring cmd = L"\"" + exe.wstring() + L"\" " + args;
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        Handle reader, writer, nullDevice, process, thread;
        if (output)
        {
            SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
            if (!CreatePipe(&reader.value, &writer.value, &sa, 0) ||
                !SetHandleInformation(reader.value, HANDLE_FLAG_INHERIT, 0)) return false;
            nullDevice.value = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE,
                FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
            if (nullDevice.value == INVALID_HANDLE_VALUE) return false;
            si.dwFlags = STARTF_USESTDHANDLES;
            si.hStdOutput = writer.value;
            si.hStdInput = si.hStdError = nullDevice.value;
        }
        PROCESS_INFORMATION pi{};
        if (!CreateProcessW(exe.c_str(), cmd.data(), nullptr, nullptr, output != nullptr,
            output ? CREATE_NO_WINDOW : CREATE_NEW_CONSOLE, nullptr, exe.parent_path().c_str(),
            &si, &pi)) return false;
        process.value = pi.hProcess;
        thread.value = pi.hThread;
        if (output)
        {
            const auto start = GetTickCount64();
            for (;;)
            {
                DWORD available = 0;
                if (GetTickCount64() - start > 90000 || output->size() > 64 * 1024 * 1024 ||
                    !PeekNamedPipe(reader.value, nullptr, 0, nullptr, &available, nullptr))
                {
                    TerminateProcess(process.value, 1);
                    return false;
                }
                if (available)
                {
                    char buffer[16384];
                    DWORD count = 0;
                    if (!ReadFile(reader.value, buffer, sizeof(buffer), &count, nullptr)) return false;
                    output->append(buffer, count);
                }
                else if (WaitForSingleObject(process.value, 10) == WAIT_OBJECT_0)
                {
                    if (!PeekNamedPipe(reader.value, nullptr, 0, nullptr, &available, nullptr)) return false;
                    if (!available) break;
                }
            }
        }
        DWORD code = 1;
        return WaitForSingleObject(process.value, INFINITE) == WAIT_OBJECT_0 &&
            GetExitCodeProcess(process.value, &code) && code == 0;
    }

}
