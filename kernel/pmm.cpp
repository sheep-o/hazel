#include <pmm.hpp>

hzl::PhysicalMemoryManager::PhysicalMemoryManager(const limine_memmap_entry *region, const limine_hhdm_response *hhdm) {
    const uint64_t base = (region->base + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
    const uint64_t end = (region->base + region->length) & ~(PAGE_SIZE - 1);

    m_base = base;
    m_page_count = (end - base) / PAGE_SIZE;

    const uint64_t bitmap_bytes =
        (m_page_count + 7) / 8;

    m_bitmap_pages =
        (bitmap_bytes + PAGE_SIZE - 1) / PAGE_SIZE;

    m_bitmap = reinterpret_cast<uint8_t*>(
        m_base + hhdm->offset
    );

    for (uint64_t i = 0; i < bitmap_bytes; i++) {
        m_bitmap[i] = 0;
    }

    for (uint64_t i = 0; i < m_bitmap_pages; i++) {
        set_bit(i);
    }
}

uint64_t hzl::PhysicalMemoryManager::AllocPage() {
    for (uint64_t i = m_bitmap_pages; i < m_page_count; i++) {
        if (!test_bit(i)) {
            set_bit(i);

            return m_base + i * PAGE_SIZE;
        }
    }

    return INVALID_PAGE;
}

void hzl::PhysicalMemoryManager::FreePage(uint64_t page) {
    if (page < m_base ||
        page % PAGE_SIZE != 0) {
        return;
    }

    uint64_t index =
        (page - m_base) / PAGE_SIZE;

    if (index >= m_page_count) {
        return;
    }

    if (index < m_bitmap_pages) {
        return;
    }

    if (!test_bit(index)) {
        return;
    }

    clear_bit(index);
}

