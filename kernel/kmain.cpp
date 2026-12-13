#include <cstdint>
#include <idt.hpp>
#include <boot/limine.h>
#include <serial.hpp>
#include <pmm.hpp>
#include <addressspace.hpp>

extern volatile uint64_t limine_base_revision[3];
extern volatile limine_framebuffer_request framebuffer_request;
extern volatile limine_memmap_request memmap_request;
extern volatile limine_hhdm_request hhdm_request;


[[noreturn]] static void halt() {
    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}


extern "C" void kmain() {
    if (!LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision)) {
        halt();
    }

    if (!framebuffer_request.response || 
        !memmap_request.response || 
        !hhdm_request.response) {
        halt();
    }

    hzl::IDT idt;
    idt.Load();

    hzl::serial::init();

    const limine_memmap_entry *largest{};

    const auto *memmap = memmap_request.response;
    for (uint64_t i = 0; i < memmap->entry_count; i++) {
        const auto *entry = memmap->entries[i];
        if (entry->type == LIMINE_MEMMAP_USABLE) {
            if (!largest || largest->length < entry->length) {
                largest = entry;
            }
        }
    }

    uint64_t pml4 = 0;
    asm volatile("mov %%cr3, %0" : "=r"(pml4));

    hzl::PhysicalMemoryManager pmm(largest, hhdm_request.response);
    hzl::AddressSpace k1(pml4, hhdm_request.response->offset, &pmm);
    hzl::AddressSpace k2(hhdm_request.response->offset, &pmm);

    k2.Load();

    hzl::serial::log("Hello from second address space\n");



    halt();
}
