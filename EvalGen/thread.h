#pragma once

enum RegulateType {
    Concise,
    Detailed
};

void regulate(const RegulateType RT);

void load_input();

void launch_threads(const int thread_num);
