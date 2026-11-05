// Copyright (C) 2026 Telechips Inc.
// SPDX-License-Identifier: LGPL-3.0-only

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

#include <cstdio>
#include <iterator>
#include <string>
#include <vector>

namespace {

std::wstring quoteArgument(const std::wstring &argument)
{
    if (argument.empty())
        return L"\"\"";
    if (argument.find_first_of(L" \t\n\v\"") == std::wstring::npos)
        return argument;

    std::wstring quoted(1, L'"');
    size_t backslashes = 0;
    for (const wchar_t character : argument) {
        if (character == L'\\') {
            ++backslashes;
            continue;
        }
        if (character == L'"') {
            quoted.append(backslashes * 2 + 1, L'\\');
            quoted.push_back(L'"');
            backslashes = 0;
            continue;
        }
        quoted.append(backslashes, L'\\');
        backslashes = 0;
        quoted.push_back(character);
    }
    quoted.append(backslashes * 2, L'\\');
    quoted.push_back(L'"');
    return quoted;
}

void writeRelayText(HANDLE relayOutput, const std::wstring &text)
{
    if (!relayOutput || relayOutput == INVALID_HANDLE_VALUE || text.empty())
        return;

    const int byteCount = WideCharToMultiByte(
        CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
        nullptr, 0, nullptr, nullptr);
    if (byteCount <= 0)
        return;

    std::string bytes(static_cast<size_t>(byteCount), '\0');
    WideCharToMultiByte(
        CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
        bytes.data(), byteCount, nullptr, nullptr);

    DWORD offset = 0;
    while (offset < static_cast<DWORD>(bytes.size())) {
        DWORD bytesWritten = 0;
        if (!WriteFile(relayOutput, bytes.data() + offset,
                       static_cast<DWORD>(bytes.size()) - offset,
                       &bytesWritten, nullptr)
            || bytesWritten == 0) {
            return;
        }
        offset += bytesWritten;
    }
    FlushFileBuffers(relayOutput);
}

void printError(HANDLE relayOutput, const wchar_t *message,
                DWORD error = GetLastError())
{
    wchar_t buffer[512]{};
    std::swprintf(buffer, std::size(buffer),
                  L"TopstFwdnPty: %ls (error %lu)\n",
                  message, static_cast<unsigned long>(error));
    writeRelayText(relayOutput, buffer);
}

void closeHandle(HANDLE &handle)
{
    if (handle && handle != INVALID_HANDLE_VALUE) {
        CloseHandle(handle);
        handle = nullptr;
    }
}

std::wstring readConsoleRow(HANDLE consoleOutput, SHORT row, SHORT width)
{
    if (width <= 0)
        return {};

    std::wstring text(static_cast<size_t>(width), L' ');
    DWORD charactersRead = 0;
    if (!ReadConsoleOutputCharacterW(consoleOutput, text.data(), width,
                                     COORD{0, row}, &charactersRead)) {
        return {};
    }
    text.resize(charactersRead);
    while (!text.empty() && text.back() == L' ')
        text.pop_back();
    return text;
}

class ConsoleRelay
{
public:
    ConsoleRelay(HANDLE consoleOutput, HANDLE relayOutput)
        : m_consoleOutput(consoleOutput), m_relayOutput(relayOutput)
    {
    }

    void capture(bool force = false)
    {
        CONSOLE_SCREEN_BUFFER_INFO info{};
        if (!GetConsoleScreenBufferInfo(m_consoleOutput, &info))
            return;

        const SHORT cursorRow = info.dwCursorPosition.Y;
        const SHORT width = info.dwSize.X;
        if (!m_initialized) {
            m_row = 0;
            m_initialized = true;
        } else if (cursorRow < m_row) {
            m_row = 0;
            m_lastPartial.clear();
        }

        while (m_row < cursorRow) {
            const std::wstring completed =
                readConsoleRow(m_consoleOutput, m_row, width);
            if (completed != m_lastPartial)
                writeRelayText(m_relayOutput, L"\r" + completed);
            writeRelayText(m_relayOutput, L"\n");
            ++m_row;
            m_lastPartial.clear();
            m_candidatePartial.clear();
        }

        const std::wstring current =
            readConsoleRow(m_consoleOutput, cursorRow, width);
        if (current.empty() || current == m_lastPartial)
            return;

        // ReadConsoleOutputCharacter can observe a row while FWDN is halfway
        // through overwriting it after '\r'. Relay only a stable snapshot so a
        // transient mix such as "28% ... 18/100" cannot reach the UI.
        if (!force && current != m_candidatePartial) {
            m_candidatePartial = current;
            return;
        }
        if (force || current == m_candidatePartial) {
            writeRelayText(m_relayOutput, L"\r" + current);
            m_lastPartial = current;
            m_candidatePartial.clear();
        }
    }

private:
    HANDLE m_consoleOutput = nullptr;
    HANDLE m_relayOutput = nullptr;
    SHORT m_row = 0;
    std::wstring m_lastPartial;
    std::wstring m_candidatePartial;
    bool m_initialized = false;
};

} // namespace

int main()
{
    // Preserve QProcess's stdout pipe before AllocConsole replaces the process
    // standard handles. Captured console text is relayed to this pipe.
    HANDLE relayOutput = GetStdHandle(STD_OUTPUT_HANDLE);

    int argumentCount = 0;
    LPWSTR *argumentValues =
        CommandLineToArgvW(GetCommandLineW(), &argumentCount);
    if (!argumentValues) {
        printError(relayOutput, L"Cannot parse the command line");
        return 2;
    }

    if (argumentCount < 5
        || std::wstring(argumentValues[1]) != L"--cwd"
        || std::wstring(argumentValues[3]) != L"--") {
        writeRelayText(
            relayOutput,
            L"Usage: TopstFwdnPty --cwd <directory> -- <program> [args...]\n");
        LocalFree(argumentValues);
        return 2;
    }

    const std::wstring workingDirectory = argumentValues[2];
    std::wstring childCommandLine;
    for (int index = 4; index < argumentCount; ++index) {
        if (!childCommandLine.empty())
            childCommandLine.push_back(L' ');
        childCommandLine.append(quoteArgument(argumentValues[index]));
    }
    LocalFree(argumentValues);

    // FWDN buffers stdout when it sees a pipe or ConPTY. A hidden real console
    // gives it the same character-device output it receives in a normal shell.
    if (GetConsoleCP() == 0 && !AllocConsole()) {
        printError(relayOutput, L"Cannot allocate the FWDN console");
        return 3;
    }
    if (HWND consoleWindow = GetConsoleWindow())
        ShowWindow(consoleWindow, SW_HIDE);

    SECURITY_ATTRIBUTES securityAttributes{};
    securityAttributes.nLength = sizeof(securityAttributes);
    securityAttributes.bInheritHandle = TRUE;
    HANDLE consoleInput = CreateFileW(
        L"CONIN$", GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, &securityAttributes,
        OPEN_EXISTING, 0, nullptr);
    HANDLE consoleOutput = CreateFileW(
        L"CONOUT$", GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, &securityAttributes,
        OPEN_EXISTING, 0, nullptr);
    if (consoleInput == INVALID_HANDLE_VALUE
        || consoleOutput == INVALID_HANDLE_VALUE) {
        printError(relayOutput, L"Cannot open the FWDN console buffer");
        closeHandle(consoleInput);
        closeHandle(consoleOutput);
        FreeConsole();
        return 4;
    }

    SetConsoleOutputCP(CP_UTF8);
    SetConsoleScreenBufferSize(consoleOutput, COORD{240, 5000});
    SetConsoleCursorPosition(consoleOutput, COORD{0, 0});

    STARTUPINFOW startupInfo{};
    startupInfo.cb = sizeof(startupInfo);
    startupInfo.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    startupInfo.wShowWindow = SW_HIDE;
    startupInfo.hStdInput = consoleInput;
    startupInfo.hStdOutput = consoleOutput;
    startupInfo.hStdError = consoleOutput;
    PROCESS_INFORMATION processInfo{};
    std::vector<wchar_t> mutableCommandLine(
        childCommandLine.begin(), childCommandLine.end());
    mutableCommandLine.push_back(L'\0');

    const BOOL started = CreateProcessW(
        nullptr, mutableCommandLine.data(), nullptr, nullptr, TRUE,
        CREATE_UNICODE_ENVIRONMENT,
        nullptr, workingDirectory.c_str(), &startupInfo, &processInfo);
    if (!started) {
        printError(relayOutput, L"Cannot start the FWDN process");
        closeHandle(consoleInput);
        closeHandle(consoleOutput);
        FreeConsole();
        return 5;
    }
    closeHandle(processInfo.hThread);

    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    if (job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags =
            JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (!SetInformationJobObject(
                job, JobObjectExtendedLimitInformation,
                &limits, sizeof(limits))
            || !AssignProcessToJobObject(job, processInfo.hProcess)) {
            closeHandle(job);
        }
    }

    ConsoleRelay relay(consoleOutput, relayOutput);
    while (WaitForSingleObject(processInfo.hProcess, 30) == WAIT_TIMEOUT)
        relay.capture();
    relay.capture();
    relay.capture(true);

    DWORD exitCode = 1;
    GetExitCodeProcess(processInfo.hProcess, &exitCode);
    closeHandle(processInfo.hProcess);
    closeHandle(consoleInput);
    closeHandle(consoleOutput);
    closeHandle(job);
    FreeConsole();
    return static_cast<int>(exitCode);
}
