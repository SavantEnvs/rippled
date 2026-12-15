// SHAMap tree-node decoding as done for nodes received from peers
// (makeFromWire) and read from the node store (makeFromPrefix): inner (full and
// compressed), transaction, transaction+metadata and account-state leaves.
#include <xrpl/basics/detail/IntrusivePointer.ipp>  // IWYU pragma: keep
#include <xrpl/json/json_writer.h>
#include <xrpl/basics/Slice.h>
#include <xrpl/protocol/Serializer.h>
#include <xrpl/shamap/SHAMapInnerNode.h>
#include <xrpl/shamap/SHAMapTreeNode.h>

#include <cstddef>
#include <cstdint>
#include <exception>

using namespace xrpl;

extern "C" int
LLVMFuzzerTestOneInput(std::uint8_t const* data, std::size_t size)
{
    Slice const raw(data, size);
    try
    {
        auto n = SHAMapTreeNode::makeFromWire(raw);
        // SHAMapInnerNode::serializeForWire requires a non-empty node (it
        // XRPL_ASSERTs !isEmpty()); SHAMap never serializes an empty inner node.
        bool const serializable = n &&
            (!n->isInner() || !static_cast<SHAMapInnerNode const&>(*n).isEmpty());
        if (n)
        {
            (void)n->getString(SHAMapNodeID{});
            n->updateHash();
        }
        if (serializable)
        {
            Serializer s;
            n->serializeForWire(s);
            Serializer p;
            n->serializeWithPrefix(p);
            // Round trip: what we serialize must parse back.
            (void)SHAMapTreeNode::makeFromWire(s.slice());
        }
    }
    catch (std::exception const&)
    {
    }
    try
    {
        auto n = SHAMapTreeNode::makeFromPrefix(raw, SHAMapHash{});
        if (n && (!n->isInner() || !static_cast<SHAMapInnerNode const&>(*n).isEmpty()))
        {
            Serializer s;
            n->serializeForWire(s);
        }
    }
    catch (std::exception const&)
    {
    }
    return 0;
}
