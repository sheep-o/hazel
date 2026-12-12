#ifndef HAZEL_PMM_H
#define HAZEL_PMM_H

#include <boot/limine.h>

namespace hzl {

class PhysicalMemoryManager {
public:
    PhysicalMemoryManager(const limine_memmap_entry *region, const limine_hhdm_response *hhdm);
    ~PhysicalMemoryManager() = default;
    PhysicalMemoryManager(const PhysicalMemoryManager &) = delete;
    PhysicalMemoryManager &operator=(const PhysicalMemoryManager &) = delete;

    uint64_t AllocPage();
    void FreePage(uint64_t page);

    static constexpr uint64_t INVALID_PAGE = 0;
    static constexpr uint64_t PAGE_SIZE = 4096;

private:
    uint64_t m_base;
    uint64_t m_page_count;
    uint64_t m_bitmap_pages;
    uint8_t *m_bitmap;

    void set_bit(uint64_t index) {
        m_bitmap[index / 8] |=
            static_cast<uint8_t>(1u << (index % 8));
    }

    void clear_bit(uint64_t index) {
        m_bitmap[index / 8] &=
            static_cast<uint8_t>(~(1u << (index % 8)));
    }

    bool test_bit(uint64_t index) const {
        return (m_bitmap[index / 8] &
                (1u << (index % 8))) != 0;
    }

};


}

#endif //HAZEL_PMM_H