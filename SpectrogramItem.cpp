
#include "SpectrogramItem.h"


#include <QDebug>
#include <QDateTime>
#include <QFile>
#include <QImage>



void getFrameIndexByPixels(int pixels, qint64 startFrameIndex, qint64 stopFrameIndex, QVector<int>& destVec)
{
    bool showStraightLines = false;
    int blockSampleCount = stopFrameIndex - startFrameIndex;
    if(blockSampleCount <= 0)
    {
        return;
    }

    if (blockSampleCount <= pixels) {
        showStraightLines = true;
    } else {
        showStraightLines = false;
    }
    if (showStraightLines) {//显示折线
        destVec.resize(blockSampleCount);
        for (qint64 i = 0; i < blockSampleCount; i++) {
            destVec[i] = i + startFrameIndex;
        }
    } else {
        qint64 step = blockSampleCount / pixels;
        destVec.resize(pixels);
        destVec[0] = startFrameIndex;
        destVec[1] = startFrameIndex + (step - startFrameIndex % step);

        auto newStartIdx = destVec[1];
        for (int i = 2; i < pixels; i++) {
            int index = newStartIdx + step * (i - 1);
            destVec[i] = index;
        }
    }
}


SpectrogramWorker::SpectrogramWorker(QObject* parent)
    : QObject(parent)
{

}

void SpectrogramWorker::calcSpec(StudioSepFrameParams params, StudioSpecOpts specOpts, int width, bool isAllocate, QByteArray pcmData)
{
    m_mutex.lock();
    //qDebug() << __FUNCTION__ << "start" ;
    m_stop = false;
    getFrameIndexByPixels(width, 0, params.sampleCount, m_where);
    params.sampleData = (short*)pcmData.data();
    params.sampleIndex = m_where.data();
    params.sampleIndexSize = width;
    params.start_idx = 0;
    params.stop_idx = params.sampleIndexSize - 1;
    m_spectDataMat.reset(new float[specOpts.NFFT / 2 * width]);
    memset(m_spectDataMat.get(), 0, specOpts.NFFT / 2 * width * sizeof(float));
    int imgWidth = width;
    int imgHeight = specOpts.NFFT / 2;
    specOpts.specDataMat = m_spectDataMat.get();
    if(specOpts.mean_spec_idx >=0)
    {
        StudioMeanSpecOptSetFree(&specOpts);
        specOpts.mean_spec_idx = -1;
        StudioMeanSpecOptSetNew(&params, &specOpts);
    }else{
        StudioMeanSpecOptSetNew(&params, &specOpts);
    }

    StudioCalcSpec(&params, &specOpts, nullptr, 0, &m_stop, &calcSpecProgress, nullptr);

    QImage img(imgWidth, imgHeight, QImage::Format_ARGB32);
    float *specData = specOpts.specDataMat;
    float urange = specOpts.lowDB; // 0 db
    float lrange = -specOpts.highDB; //-100 db default
    float range = urange - lrange;
    uint32_t color = 0;
    unsigned int *imgData = reinterpret_cast<unsigned int*>(img.bits());
    for (int j = 0; j < imgWidth; j++) {
        if(m_stop)//中断图谱计算
            break;
        for (int i = 0; i < imgHeight; i++) {
            if(m_stop)//中断图谱计算
                break;
            float value;
            float level;
            value = specData[i + j * imgHeight];
            level = (value - lrange) / range;
            color = ColorMapFactory::getInstance()->getColor(level, ColorMapType(0));
            imgData[j  + (imgHeight - 1 - i) * imgWidth] = color;
        }
    }
    //qDebug() << __FUNCTION__ << "end" << m_stop;
    m_mutex.unlock();
    emit sigCalcFinished(img);
}


SpectrogramItem::SpectrogramItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{

    m_specWorker = new SpectrogramWorker;
    m_calcThread = new QThread;
    m_specWorker->moveToThread(m_calcThread);
    m_calcThread->start();

    qRegisterMetaType<StudioSepFrameParams>("StudioSepFrameParams");
    qRegisterMetaType<StudioSpecOpts>("StudioSpecOpts");
    qRegisterMetaType<QByteArray>("QByteArray");

    connect(this, &SpectrogramItem::widthChanged,
            this, &SpectrogramItem::widthChangedSlot);

    connect(this, &SpectrogramItem::heightChanged,
            this, &SpectrogramItem::heightChangedSlot);

    connect(this, &SpectrogramItem::sigCalcSpec,
            m_specWorker, &SpectrogramWorker::calcSpec);

    connect(m_specWorker, &SpectrogramWorker::sigCalcFinished,
            this, [this](QImage img){
                m_specImg = img;
                this->update();
            });
}


void SpectrogramItem::calcImage()
{
    disconnect(this, &SpectrogramItem::sigCalcSpec,
            m_specWorker, &SpectrogramWorker::calcSpec);
    auto sampleCount = m_pcmData.size() / 2;
    StudioSepFrameParams          params{};
    params.sampleData = (short*)m_pcmData.data();
    params.sampleCount = sampleCount;
    //params.sampleIndexSize = m_where.size();
    //params.sampleIndex = m_where.data();
    params.start_idx = 0;
    params.stop_idx = (sampleCount > 0) ? (sampleCount - 1) : 0;
    params.fs = 16000;
    params.bits = 16;

    StudioSpecOpts                specOpts{};
    specOpts.bandWidth = 300;
    specOpts.preCoe = 0.54;
    specOpts.winFlag = 3;
    specOpts.lowDB = 0;
    specOpts.highDB = 35;
    specOpts.attenDB = 10;
    specOpts.spec_enhance_method = 3;
    specOpts.NFFT = 2048;
    specOpts.db_revise = 0;
    specOpts.is_adaptive_spec = true;
    m_specWorker->m_stop = true;
    qDebug() << __FUNCTION__ << "emit" << m_specWorker->m_stop;
    connect(this, &SpectrogramItem::sigCalcSpec,
            m_specWorker, &SpectrogramWorker::calcSpec);
    emit sigCalcSpec(params, specOpts, width(), m_isAllocate, m_pcmData);
}


void SpectrogramItem::loadFile(const QString filePath)
{
    QFile file(filePath);
    if(file.open(QFile::ReadOnly))
    {
        m_pcmData = file.readAll();
        file.close();
    }

    calcImage();
    update();
}


void SpectrogramItem::heightChangedSlot()
{
    //qDebug() << __FUNCTION__;
    m_isAllocate = false;
    calcImage();
    update();
}
void SpectrogramItem::widthChangedSlot()
{
    //qDebug() << __FUNCTION__;
    m_isAllocate = false;
    calcImage();
    update();
}

void SpectrogramItem::paint(QPainter* painter){
    painter->drawImage(this->boundingRect(), m_specImg);
}

