// SHAMap proof-path verification (SHAMap::verifyProofPath), which decodes a
// list of wire-format nodes and walks inner-node branches toward a key. Input:
// 32-byte root hash, 32-byte key, then nodes as [u16 big-endian length][bytes].
#include <xrpl/basics/detail/IntrusivePointer.ipp>  // IWYU pragma: keep
#include <xrpl/basics/Blob.h>
#include <xrpl/basics/base_uint.h>
#include <xrpl/shamap/SHAMap.h>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <vector>

using namespace xrpl;

extern "C" int
LLVMFuzzerTestOneInput(std::uint8_t const* data, std::size_t size)
{
    if (size < 64)
        return -1;
    uint256 const root = uint256::fromVoid(data);
    uint256 const key = uint256::fromVoid(data + 32);
    std::vector<Blob> path;
    std::size_t i = 64;
    while (i + 2 <= size)
    {
        std::size_t len = (std::size_t(data[i]) << 8) | data[i + 1];
        i += 2;
        if (len > size - i)
            len = size - i;
        path.emplace_back(data + i, data + i + len);
        i += len;
    }
    try
    {
        (void)SHAMap::verifyProofPath(root, key, path);
    }
    catch (std::exception const&)
    {
    }
    return 0;
}
