// Textual keys/addresses from RPC and config: base58 tokens for every token type
// (fast decoder), AccountID / PublicKey / SecretKey / Seed parsing, generic seeds
// (RFC1751 words, hex, passphrase) and hex / base64 decoding, with a re-encode
// round-trip check.
#include <xrpl/json/json_writer.h>
#include <xrpl/basics/StringUtilities.h>
#include <xrpl/basics/base64.h>
#include <xrpl/basics/contract.h>
#include <xrpl/protocol/AccountID.h>
#include <xrpl/protocol/PublicKey.h>
#include <xrpl/protocol/SecretKey.h>
#include <xrpl/protocol/Seed.h>
#include <xrpl/protocol/tokens.h>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <string>

using namespace xrpl;

extern "C" int
LLVMFuzzerTestOneInput(std::uint8_t const* data, std::size_t size)
{
    std::string const s(reinterpret_cast<char const*>(data), size);
    try
    {
        for (auto t :
             {TokenType::None,
              TokenType::NodePublic,
              TokenType::NodePrivate,
              TokenType::AccountID,
              TokenType::AccountPublic,
              TokenType::AccountSecret,
              TokenType::FamilySeed})
        {
            auto const d = decodeBase58Token(s, t);
            if (!d.empty() && encodeBase58Token(t, d.data(), d.size()) != s)
                std::abort();  // a decoded token must re-encode to the input
        }
        if (auto a = parseBase58<AccountID>(s))
            (void)toBase58(*a);
        (void)parseBase58<PublicKey>(TokenType::NodePublic, s);
        (void)parseBase58<PublicKey>(TokenType::AccountPublic, s);
        (void)parseBase58<SecretKey>(TokenType::NodePrivate, s);
        if (auto seed = parseBase58<Seed>(s))
            (void)generateKeyPair(KeyType::Secp256k1, *seed);
        if (auto g = parseGenericSeed(s))
            (void)seedAs1751(*g);
        (void)strUnHex(s);
        (void)base64Decode(s);
    }
    catch (std::exception const&)
    {
    }
    return 0;
}
