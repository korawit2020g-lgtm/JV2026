#pragma once

// The VS2026 x64 configuration adds this directory to its include path.
// The original Win32 toolchain continues to use Microsoft's legacy headers.
#include <functional>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace stdext
{
    // Preserve the legacy traits interface: unary hashing and binary ordering.
    template <class Key, class Compare = std::less<Key> >
    class hash_compare
    {
    public:
        enum { bucket_size = 4, min_buckets = 8 };

        hash_compare() : compare_() {}
        explicit hash_compare(const Compare& compare) : compare_(compare) {}

        size_t operator()(const Key& key) const
        {
            return std::hash<Key>()(key);
        }

        bool operator()(const Key& left, const Key& right) const
        {
            return compare_(left, right);
        }

    private:
        Compare compare_;
    };

    namespace ran_legacy_hash_detail
    {
        template <class Key, class Traits>
        struct equal_from_order
        {
            bool operator()(const Key& left, const Key& right) const
            {
                const Traits traits;
                return !traits(left, right) && !traits(right, left);
            }
        };
    }

    // Existing callers supply only Key and mapped value (or Key for sets).
    // Iteration order remains unspecified, as in the original hash containers;
    // container object representations must never be used as a file/wire format.
    template <class Key, class T, class Traits = hash_compare<Key>,
        class Allocator = std::allocator<std::pair<const Key, T> > >
    using hash_map = std::unordered_map<Key, T, Traits,
        ran_legacy_hash_detail::equal_from_order<Key, Traits>, Allocator>;

    template <class Key, class Traits = hash_compare<Key>,
        class Allocator = std::allocator<Key> >
    using hash_set = std::unordered_set<Key, Traits,
        ran_legacy_hash_detail::equal_from_order<Key, Traits>, Allocator>;
}
