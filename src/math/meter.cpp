/**

 *  OSM
 *  Copyright (C) 2018  Pavel Smokotnin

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
#include "meter.h"
#include <QtGlobal>
#include <QDebug>

Meter::Meter(unsigned long size) :
    m_data(size), m_weighting(Weighting::Z), m_time(Fast),
    m_size(0),
    m_integrator(0.f),
    m_peak(0.f),
    m_peakCandidates(size), m_peakHead(0), m_peakCount(0), m_sampleIndex(0)
{
}

Meter::Meter(Weighting w, Time time) :
    m_data(DEFAULT_SIZE), m_weighting(w), m_time(time),
    m_size(0),
    m_integrator(0.f),
    m_peak(0.f),
    m_peakCandidates(DEFAULT_SIZE), m_peakHead(0), m_peakCount(0), m_sampleIndex(0)
{

}
void Meter::add(const data_t &data) noexcept
{
    const size_t capacity = m_data.size();
    if (capacity == 0) {
        return;
    }
    data_t d = std::pow(m_weighting(data), 2);
    if (std::isnan(d)) {
        d = 0;
    }

    data_t p = m_data.replace(d);
    m_integrator -= p ;

    //if (data > m_integrator) then subtruct float summation error from the result
    //to prevent stucking on low values
    data_t s, z, t = 0;
    if (d > m_integrator) {
        s = d + m_integrator;
        z = s - d;
        t = m_integrator - z;
        m_integrator = s;
        m_integrator -= t;
    } else {
        m_integrator += d;
    }

    // Expire the sample leaving the window, then remove smaller candidates
    // from the tail: the newer sample will outlive all of them.
    if (m_peakCount != 0 && m_peakCandidates[m_peakHead].sampleIndex == m_sampleIndex) {
        m_peakHead = (m_peakHead + 1) % capacity;
        --m_peakCount;
    }
    while (m_peakCount != 0) {
        const size_t tail = (m_peakHead + m_peakCount - 1) % capacity;
        if (m_peakCandidates[tail].value > d) {
            break;
        }
        --m_peakCount;
    }
    m_peakCandidates[(m_peakHead + m_peakCount) % capacity] = {d, m_sampleIndex};
    ++m_peakCount;
    m_peak = m_peakCandidates[m_peakHead].value;
    m_sampleIndex = (m_sampleIndex + 1) % capacity;

    if (m_integrator < 0.f)
        m_integrator = 0.f;

    if (m_size < m_data.size()) {
        ++m_size;
    }
}
Meter::data_t Meter::value() const noexcept
{
    if (m_size == 0)
        return std::numeric_limits<data_t>::min();

    return m_integrator / m_size;
}
Meter::data_t Meter::dB() const noexcept
{
    // 20log(sqrt(v)) = 10log(v)
    return 10.f * std::log10(value());
}

Meter::data_t Meter::peakSquared() const noexcept
{
    return m_peak;
}

Meter::data_t Meter::peakdB() const noexcept
{
    return 10.f * std::log10(m_peak);;
}

void Meter::reset() noexcept
{
    m_size = 0;
    m_integrator = 0.f;
    m_peak = 0.f;
    m_peakHead = 0;
    m_peakCount = 0;
    m_sampleIndex = 0;
    m_data.clear();
}

void Meter::setSampleRate(unsigned int sampleRate)
{
    switch (m_time) {
    case Fast:
        m_data.resize(0.125 * sampleRate);
        break;
    case Slow:
        m_data.resize(1 * sampleRate);
        break;
    }
    m_peakCandidates.resize(m_data.size());
    m_weighting.setSampleRate(sampleRate);
    reset();
}

const std::map<Meter::Time, QString>Meter::m_timeMap = {
    {Meter::Fast,   "Fast"},
    {Meter::Slow,   "Slow"}
};

QVariant Meter::availableTimes()
{
    QStringList typeList;
    for (const auto &type : m_timeMap) {
        typeList << type.second;
    }
    return typeList;
}

QString Meter::timeName(Meter::Time time)
{
    try {
        return m_timeMap.at(time);
    } catch (std::exception &e) {
        qDebug() << __FILE__ << ":" << __LINE__  << e.what();
    }
    Q_ASSERT(false);
    return "";
}

Meter::Time Meter::timeByName(QString name)
{
    auto it = std::find_if(m_timeMap.begin(), m_timeMap.end(), [name](const auto & el) {
        return el.second == name;
    });
    if (it != m_timeMap.end()) {
        return it->first;
    }
    Q_ASSERT(false);
    return Time::Fast;
}
