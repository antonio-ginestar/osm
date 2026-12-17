#ifndef CHART_SERIESBUFFERS_H
#define CHART_SERIESBUFFERS_H

#include <QOpenGLBuffer>
#include <QOpenGLContext>
#include <QOpenGLVertexArrayObject>
#include <QPointer>
#include <QThread>
#include <QGuiApplication>
#include <QVariant>
#include <memory>

namespace Chart {
// Buffer destruction uses Qt's share-group resource guards. VAOs belong to one
// context, so retain them until that context is current or is destroyed.
class SeriesBuffers
{
public:
    ~SeriesBuffers()
    {
        if (m_vertexArray && m_context &&
            QOpenGLContext::currentContext() != m_context &&
            QThread::currentThread() != qGuiApp->thread()) {
            // Qt cannot create an offscreen surface on the render thread. Keep
            // the VAO owned by its context until the next render or teardown.
            auto *pending = new QObject(m_context);
            pending->setProperty("osmPendingVertexArray", true);
            auto array = std::shared_ptr<QOpenGLVertexArrayObject>(std::move(m_vertexArray));
            QObject::connect(m_context, &QOpenGLContext::aboutToBeDestroyed, pending,
                             [array]() { array->destroy(); }, Qt::DirectConnection);
        }
    }

    bool ensureCreated(bool indexed = false)
    {
        auto *context = QOpenGLContext::currentContext();
        if (!context || (m_context && m_context != context)) {
            return false;
        }
        // Release VAOs retired while this render context was not current.
        const auto children = context->children();
        for (auto *child : children) {
            if (child->property("osmPendingVertexArray").toBool()) {
                delete child;
            }
        }
        if (!m_vertexArray) {
            m_vertexArray = std::make_unique<QOpenGLVertexArrayObject>();
        }
        m_context = context;
        if (!m_vertexBuffer.create() ||
            (!m_vertexArray->isCreated() && !m_vertexArray->create())) {
            return false;
        }
        return !indexed || m_indexBuffer.create();
    }

    GLuint vertexBufferId() const { return m_vertexBuffer.bufferId(); }
    GLuint vertexArrayId() const { return m_vertexArray ? m_vertexArray->objectId() : 0; }
    GLuint indexBufferId() const { return m_indexBuffer.bufferId(); }

private:
    QPointer<QOpenGLContext> m_context;
    QOpenGLBuffer m_vertexBuffer { QOpenGLBuffer::VertexBuffer };
    QOpenGLBuffer m_indexBuffer { QOpenGLBuffer::IndexBuffer };
    std::unique_ptr<QOpenGLVertexArrayObject> m_vertexArray;
};
}
#endif
