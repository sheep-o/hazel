#include <idt.hpp>
#include <serial.hpp>

extern uint64_t exception_isr_table[32];

hzl::IDT::IDT() {
    for (int i = 0; i < 32; i++) {
        Set(i, exception_isr_table[i], 0x28, 0);
    }
}

void hzl::IDT::Set(uint8_t i, uint64_t handler, uint16_t selector, uint8_t ist) {
    entry &e = idt_[i];

    e.offset_1 = handler & 0xffff;
    e.selector = selector;
    e.ist = ist;
    e.type_attributes = 0x8E;
    e.offset_2 = (handler >> 16) & 0xffff;
    e.offset_3 = (handler >> 32) & 0xffffffff;
    e.zero = 0;
}

void hzl::IDT::Load() {
    idtr idtr_ {sizeof(idt_) - 1, reinterpret_cast<uint64_t>(&idt_)};
    asm volatile("lidt %0" : : "m" (idtr_) : "memory");
}


extern "C" [[noreturn]] void exception_handler(uint64_t i, uint64_t error) {
    hzl::serial::init();
    hzl::serial::log("Exception %lu occurred. Error=0x%lx\n", i, error);

    while (true);
}

