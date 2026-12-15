// Generic binary object decoding without a transaction template: the first byte
// selects STObject(SerialIter, sfGeneric), STLedgerEntry (ledger-entry formats)
// or TxMeta (transaction metadata as stored in ledgers / sent by peers).
#include <xrpl/protocol/Rules.h>
#include <xrpl/json/json_writer.h>
#include <xrpl/basics/base_uint.h>
#include <xrpl/protocol/STLedgerEntry.h>
#include <xrpl/protocol/STObject.h>
#include <xrpl/protocol/Serializer.h>
#include <xrpl/protocol/TxMeta.h>

#include <cstddef>
#include <unordered_set>
#include <cstdint>
#include <exception>

using namespace xrpl;

extern "C" int
LLVMFuzzerTestOneInput(std::uint8_t const* data, std::size_t size)
{
    if (size < 1)
        return -1;
    std::uint8_t const sel = data[0] % 3;
    ++data;
    --size;
    try
    {
        switch (sel)
        {
            case 0: {
                SerialIter sit(data, size);
                STObject const o(sit, sfGeneric);
                (void)o.getJson(JsonOptions::Values::None);
                (void)o.getText();
                break;
            }
            case 1: {
                SerialIter sit(data, size);
                STLedgerEntry const sle(sit, uint256{});
                (void)sle.getJson(JsonOptions::Values::None);
                (void)sle.isThreadedType(Rules(std::unordered_set<uint256, beast::Uhash<>>{}));
                break;
            }
            default: {
                TxMeta const m(uint256{}, 1, Blob(data, data + size));
                (void)m.getJson(JsonOptions::Values::None);
                (void)m.getAffectedAccounts();
                break;
            }
        }
    }
    catch (std::exception const&)
    {
    }
    return 0;
}
