#include <addressspace.hpp>
#include <serial.hpp>

hzl::AddressSpace::Pair hzl::AddressSpace::Translate(uint64_t va) const {
    const uint64_t pml4_idx = (va >> 39) & 0x1FF;
    const uint64_t pdpt_idx = (va >> 30) & 0x1FF;
    const uint64_t pd_idx   = (va >> 21) & 0x1FF;
    const uint64_t pt_idx   = (va >> 12) & 0x1FF;

    const auto *pml4 = reinterpret_cast<uint64_t *>(m_pml4 + m_hhdm);
    uint64_t entry = pml4[pml4_idx];
    if (!has_flag(entry, Flags::PRESENT)) {
        return {};
    }

    const auto *pdpt = reinterpret_cast<uint64_t *>((entry & PAGE_MASK) + m_hhdm);
    entry = pdpt[pdpt_idx];
    if (!has_flag(entry, Flags::PRESENT)) {
        return {};
    }

    if (has_flag(entry, Flags::HUGE)) {
        return {
            true,
            (entry & 0x000FFFFFC0000000ULL) | (va & 0x3FFFFFFFULL)
        };
    }

    const auto *pd = reinterpret_cast<uint64_t *>((entry & PAGE_MASK) + m_hhdm);
    entry = pd[pd_idx];
    if (!has_flag(entry, Flags::PRESENT)) {
        return {};
    }

    if (has_flag(entry, Flags::HUGE)) {
        return {
            true,
            (entry & 0x000FFFFFFFE00000ULL) | (va & 0x1FFFFFULL)
        };
    }

    const auto *pt = reinterpret_cast<uint64_t *>((entry & PAGE_MASK) + m_hhdm);
    entry = pt[pt_idx];
    if (!has_flag(entry, Flags::PRESENT)) {
        return {};
    }

    return {
        true,
        (entry & PAGE_MASK) | (va & 0xFFF)
    };
}


bool hzl::AddressSpace::MapPage(uint64_t va, uint64_t pa, Flags flags) {
    if ((va & 0xFFF) || (pa & 0xFFF)) {
        return false;
    }

    Flags tab_flags = Flags::PRESENT | Flags::WRITEABLE;
    if (has_flag(static_cast<uint64_t>(flags), Flags::USER)) {
        tab_flags = Flags::PRESENT | Flags::WRITEABLE | Flags::USER;
    }

    const uint64_t pml4_idx = (va >> 39) & 0x1FF;
    const uint64_t pdpt_idx = (va >> 30) & 0x1FF;
    const uint64_t pd_idx   = (va >> 21) & 0x1FF;
    const uint64_t pt_idx   = (va >> 12) & 0x1FF;

    auto *pml4 = reinterpret_cast<uint64_t *>(m_pml4 + m_hhdm);
    uint64_t entry = pml4[pml4_idx];

    if (!has_flag(entry, Flags::PRESENT)) {
        uint64_t pdpt_new = m_pmm->AllocPage();
        if (pdpt_new == PhysicalMemoryManager::INVALID_PAGE) {
            return false;
        }

        auto* pdpt = reinterpret_cast<uint64_t *>(
            pdpt_new + m_hhdm
        );

        for (int i = 0; i < 512; ++i) {
            pdpt[i] = 0;
        }

        entry = pdpt_new | static_cast<uint64_t>(tab_flags);
        pml4[pml4_idx] = entry;
    }

    auto *pdpt = reinterpret_cast<uint64_t *>((entry & PAGE_MASK) + m_hhdm);
    entry = pdpt[pdpt_idx];
    if (has_flag(entry, Flags::PRESENT) &&
        has_flag(entry, Flags::HUGE)) {
        return false;
    }
    if (!has_flag(entry, Flags::PRESENT)) {
        uint64_t pd_new = m_pmm->AllocPage();
        if (pd_new == PhysicalMemoryManager::INVALID_PAGE) {
            return false;
        }

        auto* pd = reinterpret_cast<uint64_t *>(
            pd_new + m_hhdm
        );

        for (int i = 0; i < 512; ++i) {
            pd[i] = 0;
        }

        entry = pd_new | static_cast<uint64_t>(tab_flags);
        pdpt[pdpt_idx] = entry;
    }

    auto *pd = reinterpret_cast<uint64_t *>((entry & PAGE_MASK) + m_hhdm);
    entry = pd[pd_idx];
    if (has_flag(entry, Flags::PRESENT) &&
        has_flag(entry, Flags::HUGE)) {
        return false;
    }
    if (!has_flag(entry, Flags::PRESENT)) {
        uint64_t pt_new = m_pmm->AllocPage();
        if (pt_new == PhysicalMemoryManager::INVALID_PAGE) {
            return false;
        }

        auto* pt = reinterpret_cast<uint64_t *>(
            pt_new + m_hhdm
        );

        for (int i = 0; i < 512; ++i) {
            pt[i] = 0;
        }

        entry = pt_new | static_cast<uint64_t>(tab_flags);
        pd[pd_idx] = entry;
    }

    auto *pt = reinterpret_cast<uint64_t *>((entry & PAGE_MASK) + m_hhdm);
    if (has_flag(pt[pt_idx], Flags::PRESENT)) {
        return false;
    }

    pt[pt_idx] = (pa & PAGE_MASK) | static_cast<uint64_t>(flags | Flags::PRESENT);

    return true;
}


bool hzl::AddressSpace::UnmapPage(uint64_t va) {
    if (va & 0xFFF) {
        return false;
    }

    const uint64_t pml4_idx = (va >> 39) & 0x1FF;
    const uint64_t pdpt_idx = (va >> 30) & 0x1FF;
    const uint64_t pd_idx   = (va >> 21) & 0x1FF;
    const uint64_t pt_idx   = (va >> 12) & 0x1FF;

    auto *pml4 = reinterpret_cast<uint64_t *>(m_pml4 + m_hhdm);
    uint64_t entry = pml4[pml4_idx];

    if (!has_flag(entry, Flags::PRESENT)) {
        return false;
    }

    auto *pdpt = reinterpret_cast<uint64_t *>((entry & PAGE_MASK) + m_hhdm);
    entry = pdpt[pdpt_idx];
    if (has_flag(entry, Flags::PRESENT) &&
        has_flag(entry, Flags::HUGE)) {
        return false;
    }

    if (!has_flag(entry, Flags::PRESENT)) {
        return false;
    }

    auto *pd = reinterpret_cast<uint64_t *>((entry & PAGE_MASK) + m_hhdm);
    entry = pd[pd_idx];
    if (has_flag(entry, Flags::PRESENT) &&
        has_flag(entry, Flags::HUGE)) {
        return false;
    }
    if (!has_flag(entry, Flags::PRESENT)) {
        return false;
    }

    auto *pt = reinterpret_cast<uint64_t *>((entry & PAGE_MASK) + m_hhdm);
    if (!has_flag(pt[pt_idx], Flags::PRESENT)) {
        return false;
    }

    pt[pt_idx] = 0;

    asm volatile(
        "invlpg (%0)"
        :
        : "r"(va)
        : "memory"
    );

    return true;
}

void hzl::AddressSpace::Load() const {
    asm volatile("mov %0, %%cr3" : : "r"(m_pml4) : "memory");
}