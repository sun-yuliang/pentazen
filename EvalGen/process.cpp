#include "process.h"

constexpr int BUF_SIZE = 1024;

void ChildProcess::start(const std::string cmd)
{ 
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

    if (!CreateProcess(NULL, const_cast<char*>(cmd.c_str()), NULL, NULL, TRUE, 0, NULL, NULL, &siStartInfo, &piProcInfo))
        std::cout << "create process for child process " << number << "failed" << std::endl;
    else
    {
        CloseHandle(piProcInfo.hProcess);
        CloseHandle(piProcInfo.hThread);
    }
}

void WriteToProcess(ChildProcess &cp, const std::string cmd)
{
    DWORD dwWritten;
    WriteFile(cp.H_Stdin_W, const_cast<char*>(cmd.c_str()), cmd.size(), &dwWritten, NULL);
    Sleep(10);
}

void ReadFromProcess(ChildProcess &cp, std::string &rec)
{
    DWORD dwRead;
    CHAR chBuf[BUF_SIZE];
    BOOL bSuccess = FALSE;

    while (true)
    {
        bSuccess = ReadFile(cp.H_Stdout_R, chBuf, BUF_SIZE, &dwRead, NULL);

        if (!bSuccess || dwRead == 0)
            break;
        
        if (chBuf[0] == 'M')
        {
            rec = chBuf;
            break;
        }
    }
}
