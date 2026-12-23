#ifndef HAZEL_INTERRUPTS_H_
#define HAZEL_INTERRUPTS_H_

#include <cstdint>

namespace hzl {

class IDT {
public:
	IDT();
	void Set(uint8_t i, uint64_t handler, uint16_t selector, uint8_t ist = 0);
	void Load();
private:
    struct [[gnu::packed]] entry {
        uint16_t offset_1;
        uint16_t selector;
        uint8_t  ist;
        uint8_t  type_attributes;
        uint16_t offset_2;
        uint32_t offset_3;
        uint32_t zero;
    };

    struct [[gnu::packed]] idtr {
        uint16_t limit;
        uint64_t base;
    };

	entry idt_[256] {};
};


}


#endif