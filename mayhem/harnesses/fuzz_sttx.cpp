// Binary transaction decoding: STTx(SerialIter&) (Serializer, STObject field
// decoding, TxFormats templates), then the local checks, JSON rendering and
// signature checks a node runs on a transaction received from a peer or RPC.
#include <xrpl/json/json_writer.h>
#include <xrpl/basics/Slice.h>
#include <xrpl/protocol/Rules.h>
#include <xrpl/protocol/STTx.h>
#include <xrpl/protocol/Serializer.h>

#include <cstddef>
#include <unordered_set>
#include <cstdint>
#include <exception>
#include <string>

using namespace xrpl;

extern "C" int
LLVMFuzzerTestOneInput(std::uint8_t const* data, std::size_t size)
{
    try
    {
        SerialIter sit(data, size);
        STTx const tx(sit);
        std::string reason;
        bool const localOk = passesLocalChecks(tx, reason);
        (void)tx.getJson(JsonOptions::Values::None);
        (void)tx.getJson(JsonOptions::Values::None, true);
        (void)tx.getFullText();
        // Precondition: getMentionedAccounts XRPL_ASSERTs that no account
        // field is default (STTx.cpp). A node only calls it on applied
        // transactions (NetworkOPs::pubProposedAccountTransaction), which
        // have passed passesLocalChecks -> isAccountFieldOkay, the check
        // that rejects default account fields.
        if (localOk)
            (void)tx.getMentionedAccounts();
        // Rules keeps a reference to the preset set (Rules::Impl::presets_), so
        // the set must outlive `rules`. It is empty and never changed: no state
        // carries between inputs.
        static std::unordered_set<uint256, beast::Uhash<>> const presets;
        Rules const rules(presets);
        (void)tx.checkSign(rules);
        Serializer s;
        tx.add(s);
    }
    catch (std::exception const&)
    {
    }
    return 0;
}
