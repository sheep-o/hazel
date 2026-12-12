add_executable(kernel kmain.cpp boot/limine.cpp
    io.cpp
    serial.cpp
    printf.cpp
    idt.cpp
    exception.S
    pmm.cpp
    addressspace.cpp)

target_include_directories(kernel PRIVATE ../include/kernel)