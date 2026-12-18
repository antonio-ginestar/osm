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
#ifndef ARRAY_H
#define ARRAY_H

#include <algorithm>
#include <functional>
#include <memory>
#include <QtGlobal>

namespace Container {
template<typename T> class array
{
private:
    std::unique_ptr<T[]> m_data;
    size_t m_size = 0;

public:
    array() = default;
    array(size_t size, const T &value)
    {
        resize(size, value);
    }

    array(const array &) = delete;
    array &operator=(const array &) = delete;
    array(array &&) noexcept = default;
    array &operator=(array &&) noexcept = default;
    ~array() = default;

    size_t size() const
    {
        return m_size;
    }

    //! reallocate memory for the array
    void resize(const size_t &size)
    {
        if (size != m_size) {
            m_data = size > 0 ? std::make_unique<T[]>(size) : nullptr;
            m_size = size;
        }
    }

    //! resize array and fill with value
    void resize(const size_t &size, const T &value)
    {
        resize(size);
        fill(value);
    }

    //! fill array with given value
    void fill(const T &value)
    {
        if (!m_data) {
            return;
        }
        std::fill(m_data.get(), m_data.get() + m_size, value);
    }

    T *pat(const unsigned int &i)
    {
        Q_ASSERT(i < m_size);
        return &m_data[i];
    }

    const T *pat(const unsigned int &i) const
    {
        Q_ASSERT(i < m_size);
        return &m_data[i];
    }

    T &operator [](const unsigned int &i)
    {
        Q_ASSERT(i < m_size);
        return m_data[i];
    }
    const T &operator [](const unsigned int &i) const
    {
        Q_ASSERT(i < m_size);
        return m_data[i];
    }

    void each(const std::function<void(T *)> &f)
    {
        if (!m_data) {
            return;
        }
        for (size_t i = 0; i < m_size; ++i) {
            f(&m_data[i]);
        }
    }
};
}

#endif // ARRAY_H
