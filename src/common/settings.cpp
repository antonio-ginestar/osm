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
#include "settings.h"
#include "workingfolder.h"

std::mutex Settings::s_mutex;
std::unique_ptr<QSettings> Settings::m_settings;

Settings::Settings(const QString &group, QObject *parent) : QObject(parent), m_group(group)
{
    std::lock_guard<std::mutex> lock(s_mutex);
    if (!m_settings) {
        Settings::m_settings = std::make_unique<QSettings>(
            workingfolder::settingsFilePath(),
            QSettings::IniFormat
        );
    }
}
void Settings::setValue(const QString &key, const QVariant &value)
{
    group_guard guard(m_group);
    m_settings->setValue(key, value);
}
QVariant Settings::value(const QString &key, const QVariant &defaultValue)
{
    group_guard guard(m_group);
    QVariant value = m_settings->value(key);
    if (!value.isValid() && defaultValue.isValid()) {
        m_settings->setValue(key, defaultValue);
        value = m_settings->value(key);
    }
    return value;
}
Settings *Settings::getGroup(const QString &groupName)
{
    return new Settings(groupName, this);
}

Settings *Settings::getSubGroup(const QString &groupName)
{
    return getGroup(m_group + groupName);
}

void Settings::flush()
{
    std::lock_guard<std::mutex> lock(s_mutex);
    m_settings->sync();
}

void Settings::clear()
{
    group_guard guard(m_group);
    m_settings->remove(QString());
    m_settings->sync();
}
