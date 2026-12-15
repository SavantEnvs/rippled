// JSON -> STObject (STParsedJSONObject: every field type, amounts, numbers,
// paths, issues, arrays), as done for transactions submitted over JSON-RPC;
// then binary serialization and re-decoding of the result.
#include <xrpl/json/json_writer.h>
#include <xrpl/json/json_reader.h>
#include <xrpl/json/json_value.h>
#include <xrpl/protocol/STObject.h>
#include <xrpl/protocol/STParsedJSON.h>
#include <xrpl/protocol/Serializer.h>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>

using namespace xrpl;

extern "C" int
LLVMFuzzerTestOneInput(std::uint8_t const* data, std::size_t size)
{
    json::Value v;
    json::Reader r;
    if (!r.parse(std::string(reinterpret_cast<char const*>(data), size), v))
        return 0;
    try
    {
        STParsedJSONObject const parsed("fuzz", v);
        if (parsed.object)
        {
            Serializer s;
            parsed.object->add(s);
            SerialIter it(s.slice());
            STObject const o(it, sfGeneric);
            (void)o.getJson(JsonOptions::Values::None);
        }
    }
    catch (std::exception const&)
    {
    }
    return 0;
}
