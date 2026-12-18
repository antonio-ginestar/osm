/**
 *  OSM
 *  Copyright (C) 2024  Pavel Smokotnin
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef QMLTYPES_H
#define QMLTYPES_H

#include <QtQml/qqmlregistration.h>

#include "common/recentfilesmodel.h"
#include "generator/channelmodel.h"
#include "model/metertablemodel.h"
#include "source/filtersource.h"
#include "source/sourcewindowing.h"

// Re-export QML_ELEMENT types compiled into osm_core for OpenSoundMeterModule's qmltyperegistrar.
struct GeneratorChannelModelForeign {
    Q_GADGET
    QML_FOREIGN(GeneratorChannelModel)
    QML_NAMED_ELEMENT(GeneratorChannelModel)
};

struct RecentFilesModelForeign {
    Q_GADGET
    QML_FOREIGN(RecentFilesModel)
    QML_NAMED_ELEMENT(RecentFilesModel)
};

struct MeterTableModelForeign {
    Q_GADGET
    QML_FOREIGN(MeterTableModel)
    QML_NAMED_ELEMENT(MeterTableModel)
};

struct FilterSourceForeign {
    Q_GADGET
    QML_FOREIGN(FilterSource)
    QML_NAMED_ELEMENT(FilterSource)
};

struct WindowingForeign {
    Q_GADGET
    QML_FOREIGN(Windowing)
    QML_NAMED_ELEMENT(Windowing)
};

#endif // QMLTYPES_H
