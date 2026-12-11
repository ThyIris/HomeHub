#ifndef SENSOR_H
#define SENSOR_H

#include <cstddef>
#include <cstdint>
#include <QDialog>
#include <QTimer>
#include <QVector>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

#include "../../common/sqlite3.h"

class QFrame;
class QLabel;

namespace Ui {
class Sensor;
}

class Sensor : public QDialog
{
    Q_OBJECT

public:
    explicit Sensor(QWidget *parent = nullptr);
    ~Sensor();

private:
    static constexpr int kMaxTrendPoints = 1440;

    struct TrendPoint {
        double temperature = 0.0;
        double humidity = 0.0;
        double intensity = 0.0;
        double mq2_percent = 0.0;
    };

    struct ChartBundle {
        QChart *chart = nullptr;
        QChartView *view = nullptr;
        QLineSeries *series = nullptr;
        QValueAxis *axisX = nullptr;
        QValueAxis *axisY = nullptr;
    };

    int queryLatestTrend(sqlite3 *dbHandle,
                         const char *tableName,
                         TrendPoint *outPoints,
                         size_t maxCount);
    void initCharts();
    void setupSingleChart(QFrame *container, QLabel *placeholder,
                          ChartBundle &bundle, const QString &title,
                          const QString &colorHex, const QString &unit);
    void refreshChartsFromDb();

    template <typename Getter>
    void updateSingleSeries(ChartBundle &bundle,
                            const QVector<TrendPoint> &points,
                            Getter getter);

    Ui::Sensor *ui;
    ChartBundle m_tempChart;
    ChartBundle m_humidityChart;
    ChartBundle m_lightChart;
    ChartBundle m_smokeChart;
    QTimer *m_chartTimer = nullptr;
};

#endif // SENSOR_H