# Original generator output at e5b599a. Rows are zero-padded little-endian
# uint32 values. The 15x15 file concatenates freestyle, then standard.
if(SIZE EQUAL 15)
    set(expected "978f9f2ecf1a81bc423fe3ad1bea7c8dc75052154a9480dd648c54f5233aecf3")
else()
    set(expected "6db7350295404f7fe9bc310516de157a38e0c3d990bb070a85f5627ea4a54436")
endif()
file(SHA256 "${FILE}" actual)
if(NOT actual STREQUAL expected)
    message(FATAL_ERROR "Pattern table differs from 2021. Expected ${expected}, got ${actual}")
endif()
