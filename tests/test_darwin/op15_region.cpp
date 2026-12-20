#include "../../runtime/darwin/vm_region.hpp"
#include <cassert>
#include <string>
using namespace machlator::darwin::vm_region;
int main() {
    FILE* f = std::tmpfile();
    assert(f);
    std::fprintf(f, "1000-3000 rwxp 00004000 00:00 0 %s\n5000-6000 r--s 0 00:00 1\n",
                 std::string(800, 'x').c_str());
    for (unsigned n : {11,12,15,16,17,18,19,80}) {
        std::rewind(f);
        uint64_t addr=0x2300, size=99;
        uint32_t count=n, depth=0x7fffffff, out[21];
        std::memset(out, 0xff, sizeof out);
        int rc=query(f,&addr,&size,&depth,out,&count);
        if(n<12) { assert(rc==4 && out[0]==~0u && size==99); continue; }
        assert(!rc && depth==0 && addr==0x1000 && size==0x2000);
        assert(count==(n<16?12:n<17?16:n<19?17:19));
        assert(out[0]==7 && out[1]==7 && out[3]==0x4000 && out[count]==~0u);
        assert(out[count==12?8:12]==0); // is_submap
        std::rewind(f); addr=0x3000;
        assert(query(f,&addr,&size,&depth,out,&count)==0 && addr==0x5000 && size==0x1000);
        assert(out[0]==1 && out[1]==1 && out[2]==0);
        std::rewind(f); addr=0x6000;
        assert(query(f,&addr,&size,&depth,out,&count)==1);
        assert(query(f,nullptr,&size,&depth,out,&count)==4);
    }
    std::fclose(f);
    Short info{};
    uint64_t addr=reinterpret_cast<uintptr_t>(&info), size=0, orig=addr;
    uint32_t count=12, depth=100;
    f=std::fopen("/proc/self/maps","r");
    assert(query(f,&addr,&size,&depth,&info,&count)==0);
    assert(addr<=orig && orig<addr+size && (info.p.protection & 3)==3);
    std::fclose(f);
    std::puts("region ABI, boundaries, gaps, capacity, invalid args and live lookup passed");
}
