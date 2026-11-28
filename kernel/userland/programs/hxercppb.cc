// hxercpp — first C++ HypeAICode++ userland program.
#include "hcpp/userland/channel.hpp"
#include "hcpp/userland/print.hpp"
#include "hcpp/userland/heap.hpp"
#include "hcpp/userland/string.hpp"

namespace ul = hcpp::userland;

extern "C" void hxer_main(void* shared_page) {
    auto* s = static_cast<hcpp::u32*>(shared_page);
    s[0] = 0x58504342;  // 'XPCC' — C++ program proof magic
    ul::print("hxercppb: second concurrent hcpp program\n");

    void* mem = ul::allocate(64);
    ul::print("alloc=");
    ul::print_hex64(reinterpret_cast<hcpp::u64>(mem));
    ul::print("\n");
    s[1] = mem != nullptr ? 0x48454150 : 0;  // 'HEAP' proof
    if (mem != nullptr) ul::release(mem);

    ul::print_u64(ul::uptime_ns() != 0 ? 1 : 0);
    ul::print("\n");

    // object lifecycle proof: deep-copy strings and a growing vector
    // living on the channel heap inside the ring3 address space
    ul::string word("hxb");
    ul::string copy = word;
    copy.append('+');
    copy.append('+');
    ul::vector<hcpp::u32> numbers;
    for (hcpp::u32 i = 0; i < 8; ++i) numbers.push(i * 3);
    hcpp::u32 sum = 0;
    for (hcpp::size_t i = 0; i < numbers.size(); ++i) sum += numbers[i];
    const bool objects_ok = copy.equals("hxb++") && numbers.size() == 8 &&
                            sum == 84;
    s[3] = objects_ok ? 0x4F424A21 : 0;  // 'OBJ!' proof
    ul::print("objects: ");
    ul::print(copy.c_str());
    ul::print(objects_ok ? " sum=ok\n" : " sum=fail\n");

    s[2] = 1;  // completion flag
    ul::exit();
}
