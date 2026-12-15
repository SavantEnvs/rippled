// Amount parsing and arithmetic: amountFromString / amountFromJson for XRP, IOU
// and MPT assets, then STAmount multiply/divide/rounding, and Quality
// (ceilIn/ceilOut) as used by offer crossing and book_offers.
#include <xrpl/json/json_writer.h>
#include <xrpl/json/json_reader.h>
#include <xrpl/json/json_value.h>
#include <xrpl/protocol/Asset.h>
#include <xrpl/protocol/Issue.h>
#include <xrpl/protocol/MPTIssue.h>
#include <xrpl/protocol/Quality.h>
#include <xrpl/protocol/SField.h>
#include <xrpl/protocol/STAmount.h>
#include <xrpl/protocol/UintTypes.h>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>
#include <string_view>

using namespace xrpl;

namespace {

Asset
pickAsset(std::uint8_t sel)
{
    switch (sel % 3)
    {
        case 0:
            return xrpIssue();
        case 1:
            return Issue{toCurrency("USD"), noAccount()};
        default:
            return MPTIssue{MPTID{}};
    }
}

STAmount
parse(Asset const& a, std::string const& s)
{
    if (!s.empty() && (s.front() == '{' || s.front() == '"' || s.front() == '['))
    {
        json::Value v;
        json::Reader r;
        if (r.parse(s, v))
            return amountFromJson(sfAmount, v);
    }
    return amountFromString(a, s);
}

}  // namespace

extern "C" int
LLVMFuzzerTestOneInput(std::uint8_t const* data, std::size_t size)
{
    if (size < 2)
        return -1;
    std::uint8_t const sel = data[0];
    std::string_view const rest(reinterpret_cast<char const*>(data + 1), size - 1);
    auto const bar = rest.find('|');
    std::string const s1(rest.substr(0, bar));
    std::string const s2(bar == std::string_view::npos ? "1" : rest.substr(bar + 1));
    try
    {
        Asset const a1 = pickAsset(sel);
        Asset const a2 = pickAsset(sel >> 2);
        STAmount const x = parse(a1, s1);
        STAmount const y = parse(a2, s2);
        (void)x.getText();
        (void)x.getJson(JsonOptions::Values::None);
        (void)multiply(x, y, a1);
        (void)mulRound(x, y, a2, (sel & 0x10) != 0);
        if (y != beast::kZero)
        {
            (void)divide(x, y, a1);
            (void)divRound(x, y, a2, (sel & 0x20) != 0);
        }
        if (x.asset() == y.asset())
        {
            (void)(x + y);
            (void)(x - y);
        }
        if (x > beast::kZero && y > beast::kZero)
        {
            Quality const q(Amounts(x, y));
            (void)q.rate();
            (void)q.ceilIn(Amounts(x, y), x);
            (void)q.ceilOut(Amounts(x, y), y);
            (void)q.round(sel & 0x0f);
        }
    }
    catch (std::exception const&)
    {
    }
    return 0;
}
