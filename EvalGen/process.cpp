#include "process.h"

static HANDLE H_Child_Stdin_R = NULL;
static HANDLE H_Child_Stdin_W = NULL;
static HANDLE H_Child_Stdout_R = NULL;
static HANDLE H_Child_Stdout_W = NULL;

void CreateChildProcess(const char *cmd)
{ 
    SECURITY_ATTRIBUTES saAttr;
    PROCESS_INFORMATION piProcInfo;
    STARTUPINFO siStartInfo;

    // create pipe for the child process
    saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
    saAttr.bInheritHandle = TRUE;
    saAttr.lpSecurityDescriptor = NULL;

    if (!CreatePipe(&H_Child_Stdout_R, &H_Child_Stdout_W, &saAttr, 0))
        std::cout << "creating pipe for child stdout fails" << std::endl;

    if (!CreatePipe(&H_Child_Stdin_R, &H_Child_Stdin_W, &saAttr, 0))
        std::cout << "creating pipe for child stdin fails" << std::endl;

    SetHandleInformation(H_Child_Stdout_R, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(H_Child_Stdin_W, HANDLE_FLAG_INHERIT, 0);

    // create the child process using the pipe
    ZeroMemory(&piProcInfo, sizeof(PROCESS_INFORMATION));
    ZeroMemory(&siStartInfo, sizeof(STARTUPINFO));
    siStartInfo.cb = sizeof(STARTUPINFO);
    siStartInfo.hStdError = H_Child_Stdout_W;
    siStartInfo.hStdOutput = H_Child_Stdout_W;
    siStartInfo.hStdInput = H_Child_Stdin_R;
    siStartInfo.dwFlags |= STARTF_USESTDHANDLES;

    if (!CreateProcess(NULL, (char*)cmd, NULL, NULL, TRUE, 0, NULL, NULL, &siStartInfo, &piProcInfo))
        std::cout << "create process failed" << std::endl;
    else
    {
        CloseHandle(piProcInfo.hProcess);
        CloseHandle(piProcInfo.hThread);
    }
}

void WriteToPipe(const char *cmd)
{
    DWORD dwWritten;

    if (!WriteFile(H_Child_Stdin_W, (char*)cmd, strlen(cmd), &dwWritten, NULL))
        std::cout << "writing to child stdin fails" << std::endl;
}

void ReadFromPipe()
{
    DWORD dwRead, dwWritten;
    CHAR chBuf[BUF_SIZE];
    BOOL bSuccess = FALSE;

    while (true)
    {
        bSuccess = ReadFile(H_Child_Stdout_R, chBuf, BUF_SIZE, &dwRead, NULL);
        if (!bSuccess || dwRead == 0)
            break;

        bSuccess = WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), chBuf, dwRead, &dwWritten, NULL);
        if (!bSuccess)
            break;
    }
}
