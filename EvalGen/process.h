/*
 * Add #undef UNICODE at the beginning of _mingw_unicode.h
 */ 

#pragma once

#include <iostream>
#include <windows.h>

class ChildProcess {

    friend void WriteToProcess(ChildProcess &cp, const std::string cmd);
    friend void ReadFromProcess(ChildProcess &cp, std::string &rec);

public:
    ChildProcess() = default;
    ChildProcess(int num): H_Stdin_R(NULL), H_Stdin_W(NULL), H_Stdout_R(NULL), H_Stdout_W(NULL), number(num) { }
    void start(const std::string cmd);

private:
    int number;
    HANDLE H_Stdin_R = NULL;
    HANDLE H_Stdin_W = NULL;
    HANDLE H_Stdout_R = NULL;
    HANDLE H_Stdout_W = NULL;
};

void WriteToProcess(ChildProcess &cp, const std::string cmd);

void ReadFromProcess(ChildProcess &cp, std::string &rec);
