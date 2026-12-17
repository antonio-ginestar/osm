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
#include <cmath>
#include "averaging.h"

template<> bool Averaging<Complex>::isValidSample(const Complex &)
{
    return true;
}

template<> bool Averaging<float>::isValidSample(const float &v)
{
    return std::isfinite(v);
}

template<> bool Averaging<unsigned int>::isValidSample(const unsigned int &)
{
    return true;
}

template<> void Averaging<Complex>::append(unsigned int i, const Complex &value)
{
    if (i >= m_size || m_depth == 0) {
        return;
    }
    const std::size_t idx = static_cast<std::size_t>(i) * m_depth + m_head[i];
    if (m_count[i] == m_depth) {
        m_value[i] -= m_ring[idx];
        --m_collected[i];
    } else {
        ++m_count[i];
    }
    m_ring[idx] = value;
    m_value[i] += value;
    ++m_collected[i];
    m_head[i] = (m_head[i] + 1 < m_depth) ? (m_head[i] + 1) : 0;
}

template<> Complex Averaging<Complex>::value(unsigned int i) const
{
    if (i >= m_size || m_collected[i] == 0) {
        return Complex(0);
    }
    return m_value[i] / (m_collected[i] * m_gain);
}

template<> void Averaging<float>::append(unsigned int i, const float &value)
{
    if (i >= m_size || m_depth == 0) {
        return;
    }
    const std::size_t idx = static_cast<std::size_t>(i) * m_depth + m_head[i];
    if (m_count[i] == m_depth) {
        const float oldest = m_ring[idx];
        if (std::isfinite(oldest)) {
            m_value[i] -= oldest;
            --m_collected[i];
        }
    } else {
        ++m_count[i];
    }
    m_ring[idx] = value;
    if (std::isfinite(value)) {
        m_value[i] += value;
        ++m_collected[i];
    }
    m_head[i] = (m_head[i] + 1 < m_depth) ? (m_head[i] + 1) : 0;
}

template<> float Averaging<float>::value(unsigned int i) const
{
    if (i >= m_size || m_collected[i] == 0) {
        return 0.f;
    }
    return m_value[i] / (m_collected[i] * m_gain);
}

template<> void Averaging<unsigned int>::append(unsigned int i, const unsigned int &value)
{
    if (i >= m_size || m_depth == 0) {
        return;
    }
    const std::size_t idx = static_cast<std::size_t>(i) * m_depth + m_head[i];
    if (m_count[i] == m_depth) {
        m_value[i] -= m_ring[idx];
        --m_collected[i];
    } else {
        ++m_count[i];
    }
    m_ring[idx] = value;
    m_value[i] += value;
    ++m_collected[i];
    m_head[i] = (m_head[i] + 1 < m_depth) ? (m_head[i] + 1) : 0;
}

template<> unsigned int Averaging<unsigned int>::value(unsigned int i) const
{
    if (i >= m_size || m_collected[i] == 0) {
        return 0;
    }
    return m_value[i] / m_collected[i];
}
