#include "process.h"
#include <iostream>

constexpr int BUF_SIZE = 1024;

static void remove_line_break(std::string &s)
{
    std::string::size_type pos;
    while ((pos = s.find("\n")) != std::string::npos)
        s.erase(pos);
}

void ChildProcess::start(const std::string &path)
{ 
    if (started)
        return;

    SECURITY_ATTRIBUTES saAttr;
    PROCESS_INFORMATION piProcInfo;
    STARTUPINFO siStartInfo;

    saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
    saAttr.bInheritHandle = TRUE;
    saAttr.lpSecurityDescriptor = NULL;

    CreatePipe(&H_Stdout_R, &H_Stdout_W, &saAttr, 0);
    CreatePipe(&H_Stdin_R, &H_Stdin_W, &saAttr, 0);
    SetHandleInformation(H_Stdout_R, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(H_Stdin_W, HANDLE_FLAG_INHERIT, 0);

    ZeroMemory(&piProcInfo, sizeof(PROCESS_INFORMATION));
    ZeroMemory(&siStartInfo, sizeof(STARTUPINFO));
    siStartInfo.cb = sizeof(STARTUPINFO);
    siStartInfo.hStdError = H_Stdout_W;
    siStartInfo.hStdOutput = H_Stdout_W;
    siStartInfo.hStdInput = H_Stdin_R;
    siStartInfo.dwFlags |= STARTF_USESTDHANDLES;

    if (!CreateProcess(NULL, const_cast<char*>(path.c_str()), NULL, NULL, TRUE, 0, NULL, NULL, &siStartInfo, &piProcInfo))
        std::cerr << "create process failed in thread " << number << std::endl;
    else
    {
        started = true;
        CloseHandle(piProcInfo.hProcess);
        CloseHandle(piProcInfo.hThread);
    }
}

void ChildProcess::exec_cmd(const std::string &cmd, const DWORD ms)
{
    DWORD dwWritten;
    WriteFile(H_Stdin_W, const_cast<char*>(cmd.c_str()), cmd.size(), &dwWritten, NULL);
    Sleep(ms);
}

void read_pipe(ChildProcess &cp, std::string &rec, std::string &keyw)
{
    DWORD dwRead;
    CHAR chBuf[BUF_SIZE];
    auto sz = keyw.size();

    while (true)
    {
        ReadFile(cp.H_Stdout_R, chBuf, BUF_SIZE, &dwRead, NULL);
        rec = chBuf;

        if (rec.size() > sz && rec.substr(0, sz) == keyw) 
        {
            remove_line_break(rec);
            return;
        }
    }
}
