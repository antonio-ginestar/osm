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
#include "seriesfbo.h"
#include "seriesrenderer.h"
#include <memory>
#include <mutex>

using namespace Chart;

SeriesFBO::SeriesFBO(Shared::Source source, RendererCreator rc, QQuickItem *parent):
    QQuickFramebufferObject(parent),
    m_rendererCreator(std::move(rc)),
    m_source(source), m_highlighted(false)
{
    setFlag(QQuickItem::ItemHasContents);
    if (source) {
        connect(source.get(), &Abstract::Source::colorChanged, this, &QQuickItem::update);
        connect(source.get(), &Abstract::Source::readyRead,    this, &QQuickItem::update);
        connect(source.get(), &Abstract::Source::activeChanged, this, &QQuickItem::update);
    }
}

SeriesFBO::~SeriesFBO() {

}

const Shared::Source &SeriesFBO::source() const noexcept
{
    return m_source;
}

QQuickFramebufferObject::Renderer *SeriesFBO::createRenderer() const
{
    SeriesRenderer *renderer = static_cast<SeriesRenderer *>(m_rendererCreator());
    auto guard = std::make_shared<std::mutex>();
    auto alive = std::make_shared<bool>(true);
    auto connection = connect(this, &SeriesFBO::preSourceDeleted, this, [renderer, guard, alive]() {
        std::lock_guard<std::mutex> lock(*guard);
        if (*alive) {
            renderer->synchronize(nullptr);
        }
    }, Qt::DirectConnection);

    renderer->setOnDelete([this, connection, guard, alive]() {
        {
            std::lock_guard<std::mutex> lock(*guard);
            *alive = false;
        }
        disconnect(connection);
    });

    return renderer;
}
void SeriesFBO::setZIndex(qreal index)
{
    setZ(index);
}
bool SeriesFBO::highlighted() const noexcept
{
    return m_highlighted;
}
void SeriesFBO::setHighlighted(bool highlighted)
{
    if (m_highlighted != highlighted) {
        m_highlighted = highlighted;
        update();
    }
}
