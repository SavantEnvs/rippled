// Validation messages from peers: STValidation(SerialIter&, ..., checkSignature)
// with the validation format template, signing-key extraction and signature
// verification.
#include <xrpl/json/json_writer.h>
#include <xrpl/protocol/PublicKey.h>
#include <xrpl/protocol/STValidation.h>
#include <xrpl/protocol/Serializer.h>

#include <cstddef>
#include <cstdint>
#include <exception>

using namespace xrpl;

extern "C" int
LLVMFuzzerTestOneInput(std::uint8_t const* data, std::size_t size)
{
    if (size < 1)
        return -1;
    bool const check = data[0] & 1;
    try
    {
        SerialIter sit(data + 1, size - 1);
        STValidation const v(
            sit, [](PublicKey const& pk) { return calcNodeID(pk); }, {.checkSignature = check});
        (void)v.isValid();
        (void)v.getJson(JsonOptions::Values::None);
        (void)v.getSerialized();
    }
    catch (std::exception const&)
    {
    }
    return 0;
}
