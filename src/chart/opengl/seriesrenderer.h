/**
 *  OSM
 *  Copyright (C) 2021  Pavel Smokotnin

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
#ifndef SERIESRENDERER_H
#define SERIESRENDERER_H

#include <QQuickFramebufferObject>
#include <QOpenGLShaderProgram>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions>
#include <QOpenGLFunctions_3_3_Core>

#include "abstract/source.h"
#include "seriesbuffers.h"

namespace Chart {
class Plot;
class SeriesRenderer : public QQuickFramebufferObject::Renderer
{
public:
    explicit SeriesRenderer();
    virtual ~SeriesRenderer() override;
    virtual void init() = 0;
    void render() override final;
    virtual void renderSeries() = 0;

    virtual void setWeight(unsigned int weight);

    QOpenGLFramebufferObject *createFramebufferObject(const QSize &size) override;
    void synchronize(QQuickFramebufferObject *item) override;

    void setOnDelete(const std::function<void ()> &newOnDelete);

protected:
    bool ensureOpenGLBuffers(bool indexed = false);

    Plot *plot() const;

    Shared::Source m_source;
    QPointer<QQuickFramebufferObject> m_item { nullptr };
    QOpenGLShaderProgram m_program;
    QOpenGLFunctions *m_openGLFunctions;
    QOpenGLFunctions_3_3_Core *m_openGL33CoreFunctions = nullptr;
    GLfloat m_retinaScale;
    int m_colorUniform;
    GLsizei m_width, m_height;
    float m_weight;
    bool m_renderActive;

    bool m_refreshBuffers;
    unsigned int m_vertexBufferId, m_vertexArrayId, m_indexBufferId;
    std::vector<GLfloat> m_vertices;

private:
    SeriesBuffers m_buffers;
    std::mutex m_active;
    std::function<void()> m_onDelete = nullptr;
};
}
#endif // SERIESRENDERER_H
