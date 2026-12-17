#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLVersionFunctionsFactory>
#include <QTest>
#include <memory>

#include "chart/opengl/seriesbuffers.h"

class SeriesBuffersTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QSurfaceFormat format;
        format.setVersion(3, 3);
        format.setProfile(QSurfaceFormat::CoreProfile);
        m_context.setFormat(format);
        QVERIFY2(m_context.create(), "Cannot create an OpenGL context");
        m_surface.setFormat(m_context.format());
        m_surface.create();
        QVERIFY(m_surface.isValid());
        QVERIFY(m_context.makeCurrent(&m_surface));
        m_functions = QOpenGLVersionFunctionsFactory::get<QOpenGLFunctions_3_3_Core>(&m_context);
        QVERIFY2(m_functions, "OpenGL 3.3 is required for chart resource tests");
        QVERIFY(m_functions->initializeOpenGLFunctions());
    }

    void init()
    {
        QVERIFY(m_context.makeCurrent(&m_surface));
    }

    void refreshReusesObjectsWhileStorageChanges()
    {
        Chart::SeriesBuffers buffers;
        QVERIFY(buffers.ensureCreated(true));
        const auto vertex = buffers.vertexBufferId();
        const auto array = buffers.vertexArrayId();
        const auto index = buffers.indexBufferId();
        for (int capacity : {16, 32, 8, 128, 16}) {
            QVERIFY(buffers.ensureCreated(true));
            QCOMPARE(buffers.vertexBufferId(), vertex);
            QCOMPARE(buffers.vertexArrayId(), array);
            QCOMPARE(buffers.indexBufferId(), index);
            m_functions->glBindVertexArray(array);
            m_functions->glBindBuffer(GL_ARRAY_BUFFER, vertex);
            m_functions->glBufferData(GL_ARRAY_BUFFER, capacity * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
            m_functions->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index);
            m_functions->glBufferData(GL_ELEMENT_ARRAY_BUFFER, capacity * sizeof(unsigned), nullptr, GL_DYNAMIC_DRAW);
            GLint actualSize = 0;
            m_functions->glGetBufferParameteriv(GL_ARRAY_BUFFER, GL_BUFFER_SIZE, &actualSize);
            QCOMPARE(actualSize, GLint(capacity * sizeof(float)));
            QCOMPARE(m_functions->glGetError(), GLenum(GL_NO_ERROR));
        }
        m_functions->glBindVertexArray(0);
        m_functions->glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    void deletesAllObjectsInOwningContext()
    {
        auto buffers = std::make_unique<Chart::SeriesBuffers>();
        QVERIFY(buffers->ensureCreated(true));
        const auto vertex = buffers->vertexBufferId();
        const auto array = buffers->vertexArrayId();
        const auto index = buffers->indexBufferId();
        // Buffer and VAO names become live objects on first bind.
        m_functions->glBindVertexArray(array);
        m_functions->glBindBuffer(GL_ARRAY_BUFFER, vertex);
        m_functions->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index);
        m_functions->glBindVertexArray(0);
        m_functions->glBindBuffer(GL_ARRAY_BUFFER, 0);
        buffers.reset();
        QVERIFY(!m_functions->glIsBuffer(vertex));
        QVERIFY(!m_functions->glIsBuffer(index));
        QVERIFY(!m_functions->glIsVertexArray(array));
        QCOMPARE(m_functions->glGetError(), GLenum(GL_NO_ERROR));
    }

    void deletionWithoutCurrentContextIsSafe()
    {
        auto buffers = std::make_unique<Chart::SeriesBuffers>();
        QVERIFY(buffers->ensureCreated(true));
        const auto vertex = buffers->vertexBufferId();
        const auto array = buffers->vertexArrayId();
        const auto index = buffers->indexBufferId();
        m_functions->glBindVertexArray(array);
        m_functions->glBindBuffer(GL_ARRAY_BUFFER, vertex);
        m_functions->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index);
        m_functions->glBindVertexArray(0);
        m_functions->glBindBuffer(GL_ARRAY_BUFFER, 0);
        m_context.doneCurrent();
        buffers.reset();
        QVERIFY(m_context.makeCurrent(&m_surface));
        QVERIFY(!m_functions->glIsBuffer(vertex));
        QVERIFY(!m_functions->glIsBuffer(index));
        QVERIFY(!m_functions->glIsVertexArray(array));
        QCOMPARE(m_functions->glGetError(), GLenum(GL_NO_ERROR));
    }

    void rejectsUseFromAnotherContext()
    {
        Chart::SeriesBuffers buffers;
        QVERIFY(buffers.ensureCreated());
        QOpenGLContext other;
        other.setFormat(m_context.format());
        QVERIFY(other.create());
        QVERIFY(other.makeCurrent(&m_surface));
        QVERIFY(!buffers.ensureCreated());
        QVERIFY(m_context.makeCurrent(&m_surface));
    }

private:
    QOpenGLContext m_context;
    QOffscreenSurface m_surface;
    QOpenGLFunctions_3_3_Core *m_functions = nullptr;
};

QTEST_MAIN(SeriesBuffersTest)
#include "series_buffers_test.moc"
