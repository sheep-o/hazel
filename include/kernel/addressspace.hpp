#ifndef HAZEL_ADDRESSSPACE_H_
#define HAZEL_ADDRESSSPACE_H_

#include <stdint.h>
#include <pmm.hpp>

namespace hzl {

class AddressSpace {
public:
    explicit AddressSpace(uint64_t pml4, uint64_t hhdm, PhysicalMemoryManager *pmm)
        : m_pml4(pml4), m_hhdm(hhdm), m_pmm(pmm) {}

    enum class Flags : uint64_t {
        PRESENT   = (1ULL << 0),
        WRITEABLE = (1ULL << 1),
        USER      = (1ULL << 2),
        PWT       = (1ULL << 3),
        PCD       = (1ULL << 4),
        ACCESSED  = (1ULL << 5),
        DIRTY     = (1ULL << 6),
        HUGE      = (1ULL << 7),
        GLOBAL    = (1ULL << 8),
        NX        = (1ULL << 63),
    };

    struct Pair {
        bool success = false;
        uint64_t x = 0;
    };

    Pair Translate(uint64_t va) const;
    bool MapPage(uint64_t va, uint64_t pa, Flags flags);
    bool UnmapPage(uint64_t va);
    void Load() const;

private:
    uint64_t m_pml4;
    uint64_t m_hhdm;
    PhysicalMemoryManager *m_pmm;

    bool has_flag(uint64_t x, Flags flag) const {
        return (x & static_cast<uint64_t>(flag));
    }

    static constexpr uint64_t PAGE_MASK = 0x000FFFFFFFFFF000ULL;
};

constexpr AddressSpace::Flags operator|(
    AddressSpace::Flags lhs,
    AddressSpace::Flags rhs
) {
    return static_cast<AddressSpace::Flags>(
        static_cast<uint64_t>(lhs) |
        static_cast<uint64_t>(rhs)
    );
}

};

#endif