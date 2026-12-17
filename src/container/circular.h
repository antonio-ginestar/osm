/**
 *  OSM
 *  Copyright (C) 2022  Pavel Smokotnin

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
#ifndef CONTAINER_CIRCULAR_H
#define CONTAINER_CIRCULAR_H

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <vector>

namespace Container {
template<typename T> class Circular
{
public:
    // Queue operations support one producer and one consumer. reset() is a
    // consumer operation; clear(), resize(), assignment and replace() require
    // exclusive access. replace() maintains independent rolling history and
    // must not be mixed with queue reads/writes.
    Circular(size_t size) : m_size(size), m_read(0), m_write(0), m_collected(0), m_data()
    {
        m_data.resize(m_size, 0);
    }

    void operator=(Circular &other)
    {
        resize(other.size());
    }

    T read()
    {
        if (m_collected == 0) {
            return T {};
        }

        // Copy before releasing the slot to the producer.
        T value = m_data[m_read];
        ++m_read;
        if (m_read >= m_size) {
            m_read = 0;
        }
        --m_collected;
        return value;
    }

    bool write(const T &value)
    {
        // Reject the newest sample on overflow. The producer must never move
        // the consumer cursor or overwrite a slot the consumer may be reading.
        if (m_collected >= m_size) {
            return false;
        }
        T *v = m_data.data() + m_write;
        *v = value;
        ++m_write;
        if (m_write >= m_size) {
            m_write = 0;
        }
        ++m_collected;
        return true;
    }

    const T replace(const T &value)
    {
        if (m_size == 0) {
            return T {};
        }
        T *v_ptr = m_data.data() + m_write;
        T v = *v_ptr;
        *v_ptr = value;
        ++m_write;
        if (m_write >= m_size) {
            m_write = 0;
        }
        return v;
    }

    void reset()
    {
        // Discard a snapshot of unread samples without touching the producer's
        // cursor. Samples published after the snapshot remain queued.
        const size_t count = m_collected.load();
        if (count != 0) {
            m_read = (m_read + count) % m_size;
            m_collected -= count;
        }
    }

    void clear()
    {
        std::fill(m_data.begin(), m_data.end(), T {});
        m_read = 0;
        m_write = 0;
        m_collected = 0;
    }

    size_t collected() const
    {
        return m_collected;
    }

    size_t size() const
    {
        return m_size;
    }

    void resize(size_t size)
    {
        m_size = size;
        m_data.resize(size);
        clear();
    }
private:
    std::atomic<size_t> m_size;
    std::atomic<size_t> m_read, m_write, m_collected;
    std::vector<T> m_data;
};
}

#endif // CONTAINER_CIRCULAR_H
