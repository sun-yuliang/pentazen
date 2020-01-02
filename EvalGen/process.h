/*
 * Add #undef UNICODE at the beginning of _mingw_unicode.h
 * to disable support for UNICODE
 */ 

#pragma once

#include <windows.h>
#include <string>

class ChildProcess {

    friend void read_pipe(ChildProcess &cp, std::string &res, std::string &keyw);

public:
    ChildProcess() = default;
    ChildProcess(int num): number(num), started(false), H_Stdin_R(NULL), H_Stdin_W(NULL), H_Stdout_R(NULL), H_Stdout_W(NULL) { }
    void start(const std::string &path);
    void exec_cmd(const std::string &cmd, const DWORD ms);

private:
    int number;
    bool started;
    HANDLE H_Stdin_R = NULL;
    HANDLE H_Stdin_W = NULL;
    HANDLE H_Stdout_R = NULL;
    HANDLE H_Stdout_W = NULL;
};

void read_pipe(ChildProcess &cp, std::string &res, std::string &keyw);
