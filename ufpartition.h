#pragma once
#include <vector>
#include <iostream>

/**
 * tracks partition of numbers 0 .. n-1, allowing both union-find operations and iteration over partition elements;
 * N must be an integer type large enough to represent n-1;
 * implemented using path-halving but does not track rank or size - instead union keeps smallest element as root;
 * this leads to a worst-case amortized complexity of O(log n) for find and merge;
 * expected amortized complexity (under uniform random distribution) is still close to O(1) though: the partition with smaller root is likely the larger one
 */
template<typename N>
class ufpartition
{

private:
    /**
     * combines union-find tree with linked-list of elements;
     * parents in union-find tree are always smaller than their children;
     * list starts with tree root, with its parent pointing to the end of the list
     */
    struct ndata
    {
        N parent; // parent in union-find tree structure (or last list element)
        N next; // next list entry; 0 (which is always the root of its partition) indicates end-of-list
    };
    std::vector<ndata> data;

public:

    // initialize with size n
    ufpartition(size_t n = 0) : data(n) { reset(n); }

    size_t size() const { return data.size(); }

    // identify partition roots as the only elements whose parent entry is not smaller
    bool is_root(N a) const { return data[a].parent >= a; }

    // adds the next available number to the partition as singleton set and returns it
    N add()
    {
        const N next = data.size();
        data.push_back({next, 0});
        return next;
    }

    // reset all elements to singletons
    void reset(size_t n)
    {
        data.resize(n);
        size_t max_elem = data.size();
        for (N i = 0; i < max_elem; i++)
            data[i] = {i, 0};
    }

    // returns minimal number belonging to the same set as a
    N find(N a)
    {
        while (!is_root(a))
        {
            const N p = data[a].parent;
            if (is_root(p))
                return p;
            a = data[a].parent = data[p].parent;
        }
        return a;
    }

    // combines the sets a and b belong to; returns whether a and b originally belonged to different sets
    bool merge(N a, N b)
    {
        N ra = find(a), rb = find(b);
        if (ra == rb)
            return false;
        if (ra > rb)
            std::swap(ra, rb);
        // merge element lists
        data[data[ra].parent].next = rb;
        data[ra].parent = data[rb].parent;
        // merge union trees
        data[rb].parent = ra;
        return true;
    }

    /**
     * returns next set element in list order, or 0 if current is the last element;
     * iterate using current = find(x); do ... while (current = next(current));
     */
    N next(N current) const
    {
        return data[current].next;
    }

    friend std::ostream& operator<<(std::ostream &out, const ufpartition<N> &ufp)
    {
        bool first = true;
        for (size_t root = 0; root < ufp.data.size(); root++)
            if (ufp.is_root(root))
            {
                if (!first)
                    out << '|';
                else
                    first = false;
                out << root;
                N current = ufp.next(root);
                while (current)
                {
                    out << ',' << current;
                    current = ufp.next(current);
                }
            }
        return out;
    }

};
