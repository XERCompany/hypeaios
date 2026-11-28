// hxercpp — first C++ HypeAICode++ userland program.
#include "hcpp/userland/channel.hpp"
#include "hcpp/userland/print.hpp"
#include "hcpp/userland/heap.hpp"

namespace ul = hcpp::userland;

extern "C" void hxer_main(void* shared_page) {
    auto* s = static_cast<hcpp::u32*>(shared_page);
    s[0] = 0x58504343;  // 'XPCC' — C++ program proof magic
    ul::print("hxercpp: hello from hcpp c++ userland\n");

    void* mem = ul::allocate(64);
    ul::print("alloc=");
    ul::print_hex64(reinterpret_cast<hcpp::u64>(mem));
    ul::print("\n");
    s[1] = mem != nullptr ? 0x48454150 : 0;  // 'HEAP' proof
    if (mem != nullptr) ul::release(mem);

    ul::print_u64(ul::uptime_ns() != 0 ? 1 : 0);
    ul::print("\n");
    s[2] = 1;  // completion flag
    ul::exit();
}
