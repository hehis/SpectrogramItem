
#ifndef SPECTROGRAMITEM_H
#define SPECTROGRAMITEM_H


#include <QObject>
#include <QImage>
#include <QQuickPaintedItem>
#include <QPainter>
#include <QThread>
#include <QMutex>
#include <memory>
#include "SpeechProcess.h"
#include "ColorMapFactory.h"


struct SpectTask
{
    StudioSepFrameParams params;
    StudioSpecOpts opts;
};

class SpectrogramWorker : public QObject{
    Q_OBJECT
public:
    SpectrogramWorker(QObject *parent = nullptr);

    void calcSpec(StudioSepFrameParams params, StudioSpecOpts opts, int width, bool isAllocate, QByteArray pcmData);

    static void calcSpecProgress(float percent, void * others)
    {

    }

    void process();



    bool                          m_stop{false};
signals:
    void sigCalcFinished(QImage img);
private:
    std::unique_ptr<float>        m_spectDataMat;

    QVector<int>                  m_where;
    QMutex                        m_mutex;

    QByteArray                    m_curPcmData;
};

class SpectrogramItem : public QQuickPaintedItem
{
    Q_OBJECT
public:
    SpectrogramItem(QQuickItem *parent = nullptr);

    //void getFrameIndexByPixels(int pixels, qint64 startFrameIndex, qint64 stopFrameIndex, QVector<int>& destVec);

    Q_INVOKABLE void loadFile(const QString filePath);

    void heightChangedSlot();
    void widthChangedSlot();

    static void calcSpecProgress(float percent, void * others)
    {

    }
    void paint(QPainter *) override;
signals:
    void sigCalcSpec(StudioSepFrameParams params, StudioSpecOpts opts, int width, bool isAllocate, QByteArray pcmData);
private:
    void calcImage();
private:
    //StudioSepFrameParams          m_params;
    //StudioSpecOpts                m_specOpts;
    QVector<int>                  m_where;

    QImage                        m_specImg;
    QByteArray                    m_pcmData;
    std::unique_ptr<float>        m_spectDataMat;

    bool                          m_isAllocate = true;

    QThread*                      m_calcThread;
    SpectrogramWorker*            m_specWorker;

};

#endif // SPECTROGRAMITEM_H
