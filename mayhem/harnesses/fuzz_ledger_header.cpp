// Ledger headers received from peers / the node store (deserializeHeader,
// deserializePrefixedHeader) and URL / IP endpoint strings from config and
// validator sites (parseUrl, beast::ip::Endpoint::fromStringChecked).
#include <xrpl/json/json_writer.h>
#include <xrpl/basics/Slice.h>
#include <xrpl/basics/StringUtilities.h>
#include <xrpl/beast/net/IPEndpoint.h>
#include <xrpl/protocol/LedgerHeader.h>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>

using namespace xrpl;

extern "C" int
LLVMFuzzerTestOneInput(std::uint8_t const* data, std::size_t size)
{
    if (size < 1)
        return -1;
    std::uint8_t const sel = data[0];
    Slice const body(data + 1, size - 1);
    std::string const s(reinterpret_cast<char const*>(data + 1), size - 1);
    try
    {
        switch (sel % 4)
        {
            case 0:
                (void)deserializeHeader(body, (sel & 4) != 0);
                break;
            case 1:
                (void)deserializePrefixedHeader(body, (sel & 4) != 0);
                break;
            case 2: {
                ParsedUrl u;
                (void)parseUrl(u, s);
                break;
            }
            default:
                if (auto ep = beast::ip::Endpoint::fromStringChecked(s))
                    (void)ep->toString();
                break;
        }
    }
    catch (std::exception const&)
    {
    }
    return 0;
}
