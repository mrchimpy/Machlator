#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace machlator::darwin::vm_region {
// XNU vm_region.h, pack(4). The count parameter is in 32-bit words.
// Android's flat VMAs are leaves. Unsupported accounting fields stay zero.
#pragma pack(push, 4)
struct Prefix {
    uint32_t protection, max_protection, inheritance;
    uint64_t offset;
    uint32_t tag;
};
struct Tail {
    uint32_t refs;
    uint16_t shadow;
    uint8_t external, share;
    uint32_t is_submap, behavior, object;
    uint16_t wired, flags;
};
struct Short { Prefix p; Tail t; };
struct Full { Prefix p; uint32_t pages[4]; Tail t; uint32_t reusable; uint64_t id; };
#pragma pack(pop)
static_assert(sizeof(Short) == 48 && sizeof(Full) == 76 && sizeof(Prefix) == 24);

inline int query(FILE* maps, uint64_t* address, uint64_t* size, uint32_t* depth,
                 void* info, uint32_t* count) {
    if (!address || !size || !depth || !info || !count || *count < 12) return 4;
    if (!maps) return 5;
    char line[512];
    while (std::fgets(line, sizeof line, maps)) {
        // Ignore the variable length path, including any further chunks of it.
        if (!std::strchr(line, '\n')) {
            int c;
            do { c = std::fgetc(maps); } while (c != '\n' && c != EOF);
        }
        unsigned long long lo, hi, offset;
        char perm[5]{};
        if (std::sscanf(line, "%llx-%llx %4s %llx", &lo, &hi, perm, &offset) != 4 ||
            hi <= lo || hi <= *address || std::strlen(perm) != 4) continue;
        // Return the containing mapping, or the next mapping for a hole.
        Full f{};
        f.p.protection = (perm[0]=='r' ? 1u : 0u) | (perm[1]=='w' ? 2u : 0u) |
                         (perm[2]=='x' ? 4u : 0u);
        // maps does not report maximum rights. Conservatively report current ones.
        f.p.max_protection = f.p.protection;
        f.p.inheritance = perm[3]=='s' ? 0 : 1;
        f.p.offset = offset;
        f.t.share = perm[3]=='s' ? 4 : 2;
        if (*count < 16) {
            const Short s{f.p, f.t};
            std::memcpy(info, &s, sizeof s);
            *count = 12;
        } else {
            *count = *count >= 19 ? 19 : *count >= 17 ? 17 : 16;
            std::memcpy(info, &f, *count * 4);
        }
        *address = lo;
        *size = hi - lo;
        *depth = 0;
        return 0;
    }
    return std::ferror(maps) ? 5 : 1;
}
}  // namespace machlator::darwin::vm_region
