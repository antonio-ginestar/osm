#include <atomic>
#include <thread>
#include <QTest>

#include "container/circular.h"

class CircularTest : public QObject
{
    Q_OBJECT

private slots:
    void clearZerosReplacementHistory()
    {
        Container::Circular<int> buffer(3);
        buffer.replace(1);
        buffer.replace(2);
        buffer.replace(3);
        buffer.clear();

        QCOMPARE(buffer.size(), size_t(3));
        QCOMPARE(buffer.collected(), size_t(0));
        QCOMPARE(buffer.replace(4), 0);
        QCOMPARE(buffer.replace(5), 0);
        QCOMPARE(buffer.replace(6), 0);
        QCOMPARE(buffer.replace(7), 4);
    }

    void resizeZerosHistoryAndRemainsUsable()
    {
        Container::Circular<int> buffer(3);
        buffer.replace(7);
        buffer.resize(1);
        QCOMPARE(buffer.size(), size_t(1));
        QCOMPARE(buffer.replace(8), 0);

        buffer.resize(4);
        for (int value = 1; value <= 4; ++value) {
            buffer.write(value);
        }
        QCOMPARE(buffer.collected(), size_t(4));
        for (int value = 1; value <= 4; ++value) {
            QCOMPARE(buffer.read(), value);
        }
    }

    void overflowPreservesUnreadSamples()
    {
        Container::Circular<int> buffer(3);
        for (int value = 1; value <= 5; ++value) {
            buffer.write(value);
        }

        QCOMPARE(buffer.collected(), size_t(3));
        QCOMPARE(buffer.read(), 1);
        buffer.write(6);
        QCOMPARE(buffer.read(), 2);
        QCOMPARE(buffer.read(), 3);
        QCOMPARE(buffer.read(), 6);
        QCOMPARE(buffer.collected(), size_t(0));
        QCOMPARE(buffer.read(), 0);
    }

    void resetDiscardsUnreadSamplesAndPreservesFifo()
    {
        Container::Circular<int> buffer(3);
        buffer.write(1);
        buffer.write(2);
        QCOMPARE(buffer.read(), 1);
        buffer.reset();
        QCOMPARE(buffer.collected(), size_t(0));

        buffer.write(3);
        buffer.write(4);
        buffer.write(5);
        QCOMPARE(buffer.read(), 3);
        QCOMPARE(buffer.read(), 4);
        QCOMPARE(buffer.read(), 5);
    }

    void assignmentResetsToOtherCapacity()
    {
        Container::Circular<int> source(4);
        Container::Circular<int> target(1);
        target.write(9);
        target = source;

        QCOMPARE(target.size(), size_t(4));
        QCOMPARE(target.collected(), size_t(0));
        QCOMPARE(target.replace(1), 0);
        QCOMPARE(target.replace(2), 0);
        QCOMPARE(target.replace(3), 0);
        QCOMPARE(target.replace(4), 0);
    }
};

QTEST_GUILESS_MAIN(CircularTest)
#include "circular_test.moc"
