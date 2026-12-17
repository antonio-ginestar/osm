/**
 *  OSM
 *  Copyright (C) 2019  Pavel Smokotnin

 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.

 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.

 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef AVERAGING_H
#define AVERAGING_H

#include <algorithm>
#include <cstddef>
#include <vector>
#include "complex.h"

template<typename T> class Averaging
{
private:
    // Flat per-bin ring buffer: m_size * m_depth slots, avoiding per-sample heap allocations.
    std::vector<T> m_ring;
    std::vector<T> m_value;
    std::vector<unsigned int> m_collected;
    std::vector<unsigned int> m_count;
    std::vector<unsigned int> m_head;
    float m_gain;
    unsigned int m_size;
    unsigned int m_depth;

    static bool isValidSample(const T &v);

public:
    Averaging():
        m_ring(1, T(0)),
        m_value(1, T(0)),
        m_collected(1, 0),
        m_count(1, 0),
        m_head(1, 0),
        m_gain(1.f),
        m_size(1),
        m_depth(1) {}

    void append(unsigned int i, const T &value);
    T value(unsigned int i) const;

    void setSize(unsigned int size)
    {
        m_size = size;
        m_ring.assign(static_cast<std::size_t>(m_size) * m_depth, T(0));
        m_value.assign(m_size, T(0));
        m_collected.assign(m_size, 0);
        m_count.assign(m_size, 0);
        m_head.assign(m_size, 0);
    }

    unsigned int size() const
    {
        return m_size;
    }

    void setDepth(unsigned int depth)
    {
        depth = std::max(1u, depth);
        if (depth == m_depth) {
            return;
        }

        const unsigned int oldDepth = m_depth;
        std::vector<T> newRing(static_cast<std::size_t>(m_size) * depth, T(0));

        for (unsigned int i = 0; i < m_size; ++i) {
            const unsigned int keep = std::min(m_count[i], depth);
            const std::size_t oldBase = static_cast<std::size_t>(i) * oldDepth;
            const std::size_t newBase = static_cast<std::size_t>(i) * depth;

            // Keep the most recent `keep` entries in chronological order [0..keep).
            const unsigned int oldestKept = (m_head[i] + oldDepth - keep) % oldDepth;
            T sum = T(0);
            unsigned int validCount = 0;
            for (unsigned int k = 0; k < keep; ++k) {
                const T sample = m_ring[oldBase + ((oldestKept + k) % oldDepth)];
                newRing[newBase + k] = sample;
                if (isValidSample(sample)) {
                    sum += sample;
                    ++validCount;
                }
            }
            m_value[i] = sum;
            m_collected[i] = validCount;
            m_count[i] = keep;
            m_head[i] = (keep < depth) ? keep : 0;
        }

        m_ring = std::move(newRing);
        m_depth = depth;
    }

    unsigned int depth() const
    {
        return m_depth;
    }

    float gain() const
    {
        return m_gain;
    }

    void reset()
    {
        std::fill(m_ring.begin(), m_ring.end(), T(0));
        std::fill(m_value.begin(), m_value.end(), T(0));
        std::fill(m_collected.begin(), m_collected.end(), 0u);
        std::fill(m_count.begin(), m_count.end(), 0u);
        std::fill(m_head.begin(), m_head.end(), 0u);
    }
};

template<> bool Averaging<unsigned int>::isValidSample(const unsigned int &v);
template<> bool Averaging<float>::isValidSample(const float &v);
template<> bool Averaging<Complex>::isValidSample(const Complex &v);

template<> void Averaging<unsigned int>::append(unsigned int i, const unsigned int &value);
template<> void Averaging<float>::append(unsigned int i, const float &value);
template<> void Averaging<Complex>::append(unsigned int i, const Complex &value);

template<> unsigned int Averaging<unsigned int>::value(unsigned int i) const;
template<> float Averaging<float>::value(unsigned int i) const;
template<> Complex Averaging<Complex>::value(unsigned int i) const;

#endif // AVERAGING_H
