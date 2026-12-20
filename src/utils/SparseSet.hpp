#pragma once

#include <span>
#include <vector>


template <class Id, class T>
class SparseSet
{
    static constexpr auto Undefined = std::numeric_limits<size_t>::max();

public:
    template <class... Args>
    std::pair<Id, T&> emplace(Args&&... args) noexcept
    {
        // Add object
        size_t i      = m_objects.size();
        auto&  object = m_objects.emplace_back(std::forward<Args>(args)...);
        // Get the correct id and set the links
        Id id;

        if (m_freeIds.empty())
        {
            id = static_cast<Id>(m_idToIndex.size());
            m_idToIndex.push_back(i);
        }
        else
        {
            id = m_freeIds.back();
            m_freeIds.pop_back();
            m_idToIndex[static_cast<size_t>(id)] = i;
        }

        m_indexToId.push_back(id);

        return std::pair<Id, T&>(id, object);
    }

    bool has(Id id) const noexcept
    {
        return static_cast<size_t>(id) < m_idToIndex.size() && m_idToIndex[static_cast<size_t>(id)] != Undefined;
    }

    T& get(Id id) noexcept
    {
        return m_objects[m_idToIndex[static_cast<size_t>(id)]];
    }

    const T& get(Id id) const noexcept
    {
        return m_objects[m_idToIndex[static_cast<size_t>(id)]];
    }

    void erase(Id id) noexcept
    {
        // Get the index of the object to destroy
        size_t i = m_idToIndex[static_cast<size_t>(id)];
        // Swap with the last object and update its index
        // Moving std::unordered_map may causes a segfault
        std::swap(m_objects[i], m_objects.back());
        //m_objects[i] = std::move(m_objects.back());
        Id lastObjectId                                = m_indexToId.back();
        m_idToIndex[static_cast<size_t>(lastObjectId)] = i;
        m_indexToId[i]                                 = lastObjectId;
        // Erase the last object and its index
        m_objects.pop_back();
        m_indexToId.pop_back();
        // Assign Undefined to the id
        m_idToIndex[static_cast<size_t>(id)] = Undefined;
        // Add the deleted Id to the free Ids
        m_freeIds.push_back(id);
    }

    void swap(Id a, Id b) noexcept
    {
        assert(has(a) && has(b) && "swap: both IDs must exist");

        if (a == b) // no-op
            return;

        const size_t ia = m_idToIndex[static_cast<size_t>(a)];
        const size_t ib = m_idToIndex[static_cast<size_t>(b)];

        m_idToIndex[static_cast<size_t>(a)] = ib;
        m_idToIndex[static_cast<size_t>(b)] = ia;

        m_indexToId[ia] = b;
        m_indexToId[ib] = a;
    }

    std::span<T> getObjects() noexcept
    {
        return m_objects;
    }

    std::span<const T> getObjects() const noexcept
    {
        return m_objects;
    }

    size_t getSize() const noexcept
    {
        return m_objects.size();
    }

    void reserve(size_t size) noexcept
    {
        m_idToIndex.reserve(size);
        m_freeIds.reserve(size);
        m_objects.reserve(size);
        m_indexToId.reserve(size);
    }

private:
    std::vector<size_t> m_idToIndex;
    std::vector<Id>     m_freeIds;
    std::vector<T>      m_objects;
    std::vector<Id>     m_indexToId;
};