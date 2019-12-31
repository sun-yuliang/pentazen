/*
 * Add #undef UNICODE at the beginning of _mingw_unicode.h
 */ 

#pragma once

#include <iostream>
#include <windows.h>

constexpr int BUF_SIZE = 1024;

void CreateChildProcess(const char *cmd);

void WriteToPipe(const char *cmd);

void ReadFromPipe();
