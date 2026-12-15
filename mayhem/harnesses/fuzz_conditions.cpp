// Crypto-conditions (EscrowCreate Condition / EscrowFinish Fulfillment fields):
// DER decoding of conditions and fulfillments, and fulfillment validation.
#include <xrpl/basics/Slice.h>
#include <xrpl/conditions/Condition.h>
#include <xrpl/conditions/Fulfillment.h>

#include <cstddef>
#include <cstdint>
#include <system_error>

using namespace xrpl;
using namespace xrpl::cryptoconditions;

extern "C" int
LLVMFuzzerTestOneInput(std::uint8_t const* data, std::size_t size)
{
    if (size < 2)
        return -1;
    // First byte splits the input into a condition and a fulfillment.
    std::size_t const split = 1 + (data[0] % size);
    Slice const cs(data + 1, split - 1);
    Slice const fs(data + split, size - split);
    std::error_code ec;
    auto c = Condition::deserialize(cs, ec);
    std::error_code ec2;
    auto f = Fulfillment::deserialize(fs, ec2);
    if (f)
    {
        auto const own = f->condition();
        (void)validate(*f, own);
        if (c)
        {
            (void)validate(*f, *c, Slice{});
            (void)(own == *c);
        }
    }
    return 0;
}
