// constexpr_containers.hpp: gtl::hash_map and gtl::map, simple containers for consteval code (and run time).
//
// The standard libraries lag: libstdc++ has no constexpr std::map / std::unordered_map, libc++ has a constexpr
// std::map but no std::unordered_map. Both containers here are built only on std::vector (constexpr in both), with
// no node allocation. Simple over fast: erase is O(n) in both.
//
//   gtl::hash_map<K, V, Hash = gtl::hash<K>>   open addressing (linear probing) over an index table; the entries
//                                            live in one std::vector in INSERTION ORDER, and iteration follows it
//                                            (erase keeps the order of the others)
//   gtl::map<K, V, Compare = std::less<K>>    a sorted std::vector of pairs, binary search (flat_map style);
//                                            iteration in key order
//
// value_type is std::pair<K, V> (the key is not const): do not change a key through an iterator.
// Iterators and references are invalidated by every insertion and erase (they are std::vector iterators).
// at() on a missing key throws std::out_of_range; in constant evaluation without constexpr exceptions that throw
// makes the evaluation ill-formed (not a constant expression), which is the intended error.
//
// gtl::hash<K>, the default Hash, tries in order:
//   1. k.hash_code(), when the key has that member (give a class key a constexpr hash_code() const);
//   2. hash_code(k) found by argument-dependent lookup (a constexpr free function next to the key's class);
//   3. the built-in gtl::hash_code(k) overloads, for keys that cannot have members; deterministic, never hashing an
//      address: integral types, enums, std::string / std::string_view (the characters), and (with reflection)
//      std::meta::info (consteval: __builtin_meta_hash(r) when the compiler has it, else display_string_of(r) plus
//      a few kind predicates; equal reflections give equal strings, and since keys are compared with == a
//      collision only costs probing). gtl::hash_combine(seed, h) combines hashes for a user's hash_code().
// Any other Hash: a type with constexpr std::size_t operator()(K const&) const.
//
// API, the std::unordered_map / std::map operations without buckets, node handles, allocators and heterogeneous
// lookup: begin/end/cbegin/cend, size, empty, clear, find, contains, count, equal_range, operator[], at, insert
// (value, range, initializer_list), insert_or_assign, emplace, try_emplace, erase (key, iterator, range), swap, ==;
// map also lower_bound / upper_bound. Keys are compared with == in hash_map and with Compare in map.

#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(__cpp_impl_reflection)
#include <meta>
#endif

namespace gtl {

    namespace detail {
        // FNV-1a, 64 bit
        constexpr std::size_t hash_bytes(std::string_view s) {
            std::uint64_t h = 14695981039346656037ull;
            for (char c: s) {
                h ^= static_cast<unsigned char>(c);
                h *= 1099511628211ull;
            }
            return static_cast<std::size_t>(h);
        }

        // splitmix64 finalizer: spreads consecutive integers over the table
        constexpr std::size_t mix(std::uint64_t x) {
            x ^= x >> 30;
            x *= 0xbf58476d1ce4e5b9ull;
            x ^= x >> 27;
            x *= 0x94d049bb133111ebull;
            x ^= x >> 31;
            return static_cast<std::size_t>(x);
        }
    }

    // The built-in hashes, deterministic and never hashing an address. Callable directly, e.g. to combine member
    // hashes in a class's own hash_code(): return gtl::hash_combine(gtl::hash_code(name), gtl::hash_code(id));
    template<class T>
        requires(std::is_integral_v<T> || std::is_enum_v<T>)
    constexpr std::size_t hash_code(T v) {
        if constexpr (std::is_enum_v<T>)
            return detail::mix(static_cast<std::uint64_t>(static_cast<std::underlying_type_t<T>>(v)));
        else
            return detail::mix(static_cast<std::uint64_t>(v));
    }

    // std::string and std::string_view (and string literals: the characters, not the address)
    constexpr std::size_t hash_code(std::string_view s) { return detail::hash_bytes(s); }

#if defined(__cpp_impl_reflection)
    consteval std::size_t hash_code(std::meta::info r) {
#if defined(__has_builtin) && __has_builtin(__builtin_meta_hash)
        return __builtin_meta_hash(r);
#else
        // textual identity plus a few kind predicates; equal reflections give equal strings, and a collision
        // (e.g. two closure types or two unnamed classes with the same spelling) only costs probing
        std::size_t kinds = std::meta::is_type(r) | std::meta::is_namespace(r) << 1 | std::meta::is_value(r) << 2 |
                            std::meta::is_object(r) << 3 | std::meta::is_function(r) << 4 |
                            std::meta::is_variable(r) << 5;
        return detail::hash_bytes(std::meta::display_string_of(r)) ^ detail::mix(kinds);
#endif
    }
#endif

    // the hash of a pair of values from the hash of the first (seed) and of the second (h); not symmetric
    constexpr std::size_t hash_combine(std::size_t seed, std::size_t h) {
        return detail::mix(seed ^ (h + 0x9e3779b97f4a7c15ull + (seed << 6) + (seed >> 2)));
    }

    namespace hash_lookup {
        void hash_code() = delete; // so that the unqualified hash_code(k) below finds only ADL candidates

        template<class K>
        concept member = requires(K const &k) {
            { k.hash_code() } -> std::convertible_to<std::size_t>;
        };
        template<class K>
        concept adl = requires(K const &k) {
            { hash_code(k) } -> std::convertible_to<std::size_t>;
        };
        template<class K>
        concept builtin = requires(K const &k) {
            { gtl::hash_code(k) } -> std::convertible_to<std::size_t>;
        };

        template<class K>
        constexpr std::size_t call(K const &k) {
            if constexpr (member<K>) return static_cast<std::size_t>(k.hash_code());
            else if constexpr (adl<K>) return static_cast<std::size_t>(hash_code(k));
            else return gtl::hash_code(k);
        }
    }

    // the default Hash: k.hash_code(), else hash_code(k) by ADL, else gtl::hash_code(k)
    template<class K>
    struct hash {
        constexpr std::size_t operator()(K const &k) const
            requires hash_lookup::member<K> || hash_lookup::adl<K> || hash_lookup::builtin<K>
        {
            return hash_lookup::call(k);
        }
    };

    // ---------------------------------------------------------------------------------------------------------
    template<class K, class V, class Hash = hash<K>>
    class hash_map {
    public:
        using key_type = K;
        using mapped_type = V;
        using value_type = std::pair<K, V>;
        using size_type = std::size_t;
        using hasher = Hash;
        using iterator = typename std::vector<value_type>::iterator;
        using const_iterator = typename std::vector<value_type>::const_iterator;

        constexpr hash_map() = default;
        constexpr hash_map(std::initializer_list<value_type> init) {
            for (auto const &v: init) insert(v);
        }

        constexpr size_type size() const { return entries_.size(); }
        constexpr bool empty() const { return entries_.empty(); }
        constexpr void clear() {
            entries_.clear();
            slots_.clear();
        }

        constexpr iterator begin() { return entries_.begin(); }
        constexpr iterator end() { return entries_.end(); }
        constexpr const_iterator begin() const { return entries_.begin(); }
        constexpr const_iterator end() const { return entries_.end(); }

        constexpr iterator find(K const &k) {
            size_type i = slot_of(k);
            return slots_.empty() || slots_[i] == 0 ? end() : begin() + (slots_[i] - 1);
        }
        constexpr const_iterator find(K const &k) const {
            size_type i = slot_of(k);
            return slots_.empty() || slots_[i] == 0 ? end() : begin() + (slots_[i] - 1);
        }
        constexpr bool contains(K const &k) const { return find(k) != end(); }
        constexpr size_type count(K const &k) const { return contains(k) ? 1 : 0; }

        constexpr V &at(K const &k) {
            auto it = find(k);
            if (it == end()) throw std::out_of_range("gtl::hash_map::at: no such key");
            return it->second;
        }
        constexpr V const &at(K const &k) const {
            auto it = find(k);
            if (it == end()) throw std::out_of_range("gtl::hash_map::at: no such key");
            return it->second;
        }

        constexpr V &operator[](K const &k) { return try_emplace(k).first->second; }

        template<class... Args>
        constexpr std::pair<iterator, bool> try_emplace(K k, Args &&...args) {
            if (auto it = find(k); it != end()) return {it, false};
            if (2 * (entries_.size() + 1) > slots_.size()) // load factor at most 1/2
                rehash(slots_.empty() ? 16 : 2 * slots_.size());
            slots_[slot_of(k)] = entries_.size() + 1;
            entries_.emplace_back(std::piecewise_construct, std::forward_as_tuple(std::move(k)),
                                  std::forward_as_tuple(std::forward<Args>(args)...));
            return {end() - 1, true};
        }
        constexpr std::pair<iterator, bool> insert(value_type const &v) { return try_emplace(v.first, v.second); }
        template<class M>
        constexpr std::pair<iterator, bool> insert_or_assign(K k, M &&m) {
            auto it = find(k);
            if (it == end()) return try_emplace(std::move(k), std::forward<M>(m));
            it->second = std::forward<M>(m);
            return {it, false};
        }

        constexpr size_type erase(K const &k) {
            auto it = find(k);
            if (it == end()) return 0;
            erase(it);
            return 1;
        }

        constexpr const_iterator cbegin() const { return entries_.cbegin(); }
        constexpr const_iterator cend() const { return entries_.cend(); }

        template<class It>
        constexpr void insert(It first, It last) {
            for (; first != last; ++first) insert(*first);
        }
        constexpr void insert(std::initializer_list<value_type> init) { insert(init.begin(), init.end()); }
        template<class... Args>
        constexpr std::pair<iterator, bool> emplace(Args &&...args) {
            value_type v(std::forward<Args>(args)...);
            return try_emplace(std::move(v.first), std::move(v.second));
        }
        constexpr iterator erase(iterator pos) { return erase(const_iterator(pos)); }
        constexpr iterator erase(const_iterator first, const_iterator last) {
            size_type n = first - cbegin();
            while (last != first) last = erase(--last); // from the back: earlier positions stay valid
            return begin() + n;
        }
        constexpr void swap(hash_map &o) noexcept { std::swap(*this, o); }
        friend constexpr void swap(hash_map &a, hash_map &b) noexcept { a.swap(b); }

        constexpr std::pair<iterator, iterator> equal_range(K const &k) {
            auto it = find(k);
            return {it, it == end() ? it : it + 1};
        }
        constexpr std::pair<const_iterator, const_iterator> equal_range(K const &k) const {
            auto it = find(k);
            return {it, it == end() ? it : it + 1};
        }
        // equal contents, whatever the insertion order
        friend constexpr bool operator==(hash_map const &a, hash_map const &b) {
            if (a.size() != b.size()) return false;
            for (auto const &[k, v]: a) {
                auto it = b.find(k);
                if (it == b.end() || !(it->second == v)) return false;
            }
            return true;
        }

        constexpr iterator erase(const_iterator pos) {
            size_type n = pos - entries_.cbegin();
            entries_.erase(pos);
            rehash(slots_.size()); // the entries after pos moved down by one
            return begin() + n;
        }

    private:
        // the slot holding k, or the empty slot where k would go; slots_ must not be empty unless entries_ is
        constexpr size_type slot_of(K const &k) const {
            if (slots_.empty()) return 0;
            size_type mask = slots_.size() - 1, i = Hash{}(k) & mask;
            while (slots_[i] != 0 && !(entries_[slots_[i] - 1].first == k)) i = (i + 1) & mask;
            return i;
        }
        constexpr void rehash(size_type n) { // n: a power of two
            slots_.assign(n, 0);
            for (size_type e = 0; e < entries_.size(); ++e) slots_[slot_of(entries_[e].first)] = e + 1;
        }

        std::vector<value_type> entries_; // insertion order
        std::vector<size_type> slots_;    // 0: empty, else index into entries_ + 1
    };

    // ---------------------------------------------------------------------------------------------------------
    template<class K, class V, class Compare = std::less<K>>
    class map {
    public:
        using key_type = K;
        using mapped_type = V;
        using value_type = std::pair<K, V>;
        using size_type = std::size_t;
        using key_compare = Compare;
        using iterator = typename std::vector<value_type>::iterator;
        using const_iterator = typename std::vector<value_type>::const_iterator;

        constexpr map() = default;
        constexpr map(std::initializer_list<value_type> init) {
            for (auto const &v: init) insert(v);
        }

        constexpr size_type size() const { return entries_.size(); }
        constexpr bool empty() const { return entries_.empty(); }
        constexpr void clear() { entries_.clear(); }

        constexpr iterator begin() { return entries_.begin(); }
        constexpr iterator end() { return entries_.end(); }
        constexpr const_iterator begin() const { return entries_.begin(); }
        constexpr const_iterator end() const { return entries_.end(); }

        // first element whose key is not less than k / greater than k
        constexpr iterator lower_bound(K const &k) { return begin() + bound(k, false); }
        constexpr const_iterator lower_bound(K const &k) const { return begin() + bound(k, false); }
        constexpr iterator upper_bound(K const &k) { return begin() + bound(k, true); }
        constexpr const_iterator upper_bound(K const &k) const { return begin() + bound(k, true); }

        constexpr iterator find(K const &k) {
            auto it = lower_bound(k);
            return it != end() && !Compare{}(k, it->first) ? it : end();
        }
        constexpr const_iterator find(K const &k) const {
            auto it = lower_bound(k);
            return it != end() && !Compare{}(k, it->first) ? it : end();
        }
        constexpr bool contains(K const &k) const { return find(k) != end(); }
        constexpr size_type count(K const &k) const { return contains(k) ? 1 : 0; }

        constexpr V &at(K const &k) {
            auto it = find(k);
            if (it == end()) throw std::out_of_range("gtl::map::at: no such key");
            return it->second;
        }
        constexpr V const &at(K const &k) const {
            auto it = find(k);
            if (it == end()) throw std::out_of_range("gtl::map::at: no such key");
            return it->second;
        }

        constexpr V &operator[](K const &k) { return try_emplace(k).first->second; }

        template<class... Args>
        constexpr std::pair<iterator, bool> try_emplace(K k, Args &&...args) {
            auto it = lower_bound(k);
            if (it != end() && !Compare{}(k, it->first)) return {it, false};
            return {entries_.emplace(it, std::piecewise_construct, std::forward_as_tuple(std::move(k)),
                                     std::forward_as_tuple(std::forward<Args>(args)...)),
                    true};
        }
        constexpr std::pair<iterator, bool> insert(value_type const &v) { return try_emplace(v.first, v.second); }
        template<class M>
        constexpr std::pair<iterator, bool> insert_or_assign(K k, M &&m) {
            auto it = find(k);
            if (it == end()) return try_emplace(std::move(k), std::forward<M>(m));
            it->second = std::forward<M>(m);
            return {it, false};
        }

        constexpr size_type erase(K const &k) {
            auto it = find(k);
            if (it == end()) return 0;
            entries_.erase(it);
            return 1;
        }
        constexpr iterator erase(const_iterator pos) { return entries_.erase(pos); }

        constexpr const_iterator cbegin() const { return entries_.cbegin(); }
        constexpr const_iterator cend() const { return entries_.cend(); }

        template<class It>
        constexpr void insert(It first, It last) {
            for (; first != last; ++first) insert(*first);
        }
        constexpr void insert(std::initializer_list<value_type> init) { insert(init.begin(), init.end()); }
        template<class... Args>
        constexpr std::pair<iterator, bool> emplace(Args &&...args) {
            value_type v(std::forward<Args>(args)...);
            return try_emplace(std::move(v.first), std::move(v.second));
        }
        constexpr iterator erase(iterator pos) { return entries_.erase(pos); }
        constexpr iterator erase(const_iterator first, const_iterator last) { return entries_.erase(first, last); }
        constexpr void swap(map &o) noexcept { std::swap(*this, o); }
        friend constexpr void swap(map &a, map &b) noexcept { a.swap(b); }

        constexpr std::pair<iterator, iterator> equal_range(K const &k) { return {lower_bound(k), upper_bound(k)}; }
        constexpr std::pair<const_iterator, const_iterator> equal_range(K const &k) const {
            return {lower_bound(k), upper_bound(k)};
        }
        friend constexpr bool operator==(map const &a, map const &b) { return a.entries_ == b.entries_; }

    private:
        // binary search: number of elements with key < k (upper: key <= k)
        constexpr size_type bound(K const &k, bool upper) const {
            size_type lo = 0, hi = entries_.size();
            while (lo < hi) {
                size_type mid = lo + (hi - lo) / 2;
                bool go_right = upper ? !Compare{}(k, entries_[mid].first) : Compare{}(entries_[mid].first, k);
                if (go_right) lo = mid + 1;
                else hi = mid;
            }
            return lo;
        }

        std::vector<value_type> entries_; // sorted by key
    };

} // namespace gtl
