#pragma once
#include <QObject>
#include <QQmlEngine>
#include <QJSEngine>
#include <QString>
#include <QDebug>
#include <QQuickWindow>
#include <QQmlContext>
#include <QQmlApplicationEngine>
#include <QMutex>
#include <QThread>

enum class ColorMapType
{
    Gray = 0, Parula, Heat, Jet, Turbo, Hot,  Magma, Inferno, Plasma, Viridis, Cividis, Github
};

class ColorMapFactory : public QObject
{
	Q_OBJECT

public:
    static ColorMapFactory*  getInstance();
    uint32_t getColor();
    uint32_t getColor(float &value, ColorMapType type);
    uint32_t getGray(float &value);
    uint32_t getHot(float &value);

private:
    ColorMapFactory(QObject* parent = nullptr);
    ~ColorMapFactory();
    static ColorMapFactory* m_instance;
    static float parulaData[256][3];
    static float heatData[5][3];
    static float jetData[9][3];
    static float turboData[256][3];
    //static double hotData[3][3];
    static float magmaData[256][3];
    static float infernoData[256][3];
    static float plasmaData[256][3];
    static float viridisData[256][3];
    static float cividisData[256][3];
    static float githubData[5][3];

    inline constexpr float clamp01(float x) noexcept
    {
        return (x < 0.0f) ? 0.0f : (x > 1.0f) ? 1.0f : x;
    }

    // A helper function to calculate linear interpolation
    template <std::size_t M, std::size_t N>
    uint32_t calcLerp(float &x, const float (&data)[M][N]);


};
