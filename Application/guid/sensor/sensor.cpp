#include "sensor.h"
#include "ui_sensor.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <QColor>
#include <QFrame>
#include <QLabel>
#include <QPen>
#include <QTimer>
#include <QVBoxLayout>

#include "../../common/hub.h"
#include "../../common/hub_log.h"
#include "../../common/jsonrpc.h"
#include "../../common/shm.h"

extern SensorData_t *sensor_data_shared;
extern sqlite3 *db;

Sensor::Sensor(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Sensor)
{
    ui->setupUi(this);
    connect(ui->backButton, &QPushButton::clicked, this, [this, parent]() {
        if (parent) {
            parent->show();
        }
        this->hide();
    });

    auto *sensorTimer = new QTimer(this);
    sensorTimer->setInterval(200);
    connect(sensorTimer, &QTimer::timeout, this, [this]() {
        static double humidity, temperature, intensity_clear, accel_x, accel_y, accel_z, gyro_x, gyro_y, gyro_z;
        unsigned int mq2_percent;
        if (!sensor_data_shared) {
            return;
        }
        Sensor_Lock(sensor_data_shared);

        humidity = sensor_data_shared->humidity;
        temperature = sensor_data_shared->temperature;
        intensity_clear = sensor_data_shared->intensity_clear;
        mq2_percent = sensor_data_shared->mq2_percent;
        accel_x = sensor_data_shared->accel_x;
        accel_y = sensor_data_shared->accel_y;
        accel_z = sensor_data_shared->accel_z;
        gyro_x = sensor_data_shared->gyro_x;
        gyro_y = sensor_data_shared->gyro_y;
        gyro_z = sensor_data_shared->gyro_z;

        Sensor_UnLock(sensor_data_shared);

        ui->humidityValueLabel->setText(QString::number(humidity, 'f', 1));
        ui->tempValueLabel->setText(QString::number(temperature, 'f', 1));
        ui->lightValueLabel->setText(QString::number(intensity_clear, 'f', 2));
        ui->smokeValueLabel->setText(QStringLiteral("%1").arg(mq2_percent));

        ui->accelXValueLabel->setText(QString::number(accel_x, 'f', 2));
        ui->accelYValueLabel->setText(QString::number(accel_y, 'f', 2));
        ui->accelZValueLabel->setText(QString::number(accel_z, 'f', 2));
        ui->gyroXValueLabel->setText(QString::number(gyro_x, 'f', 2));
        ui->gyroYValueLabel->setText(QString::number(gyro_y, 'f', 2));
        ui->gyroZValueLabel->setText(QString::number(gyro_z, 'f', 2));
    });
    sensorTimer->start();

    initCharts();
    refreshChartsFromDb();

    m_chartTimer = new QTimer(this);
    m_chartTimer->setInterval(60 * 1000);
    connect(m_chartTimer, &QTimer::timeout, this, &Sensor::refreshChartsFromDb);
    m_chartTimer->start();
}

int Sensor::queryLatestTrend(sqlite3 *dbHandle,
                             const char *tableName,
                             TrendPoint *outPoints,
                             size_t maxCount)
{
    if (!dbHandle || !tableName || !outPoints || maxCount == 0) {
        return -1;
    }

    /* 先全部清零：不足 maxCount 条时，数组前面自动补 0 */
    std::memset(outPoints, 0, sizeof(TrendPoint) * maxCount);

    char sql[512];
    int n = std::snprintf(sql, sizeof(sql),
                          "SELECT CAST(temperature AS REAL), "
                          "CAST(humidity AS REAL), "
                          "CAST(intensity AS REAL), "
                          "CAST(mq2_percent AS REAL) "
                          "FROM %s "
                          "ORDER BY id DESC LIMIT ?;",
                          tableName);
    if (n <= 0 || static_cast<size_t>(n) >= sizeof(sql)) {
        return -2;
    }

    sqlite3_stmt *stmt = nullptr;
    int rc = sqlite3_prepare_v2(dbHandle, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK || !stmt) {
        return -3;
    }

    sqlite3_bind_int(stmt, 1, static_cast<int>(maxCount));

    /* 从数组尾部往前填，最新数据在最后且升序，前面不足部分保持为 0 */
    size_t fetched = 0;
    while (fetched < maxCount) {
        rc = sqlite3_step(stmt);
        if (rc == SQLITE_ROW) {
            size_t dstIdx = maxCount - 1 - fetched;
            TrendPoint *p = &outPoints[dstIdx];
            p->temperature = sqlite3_column_double(stmt, 0);
            p->humidity    = sqlite3_column_double(stmt, 1);
            p->intensity   = sqlite3_column_double(stmt, 2);
            p->mq2_percent = sqlite3_column_double(stmt, 3);
            fetched++;
        } else if (rc == SQLITE_DONE) {
            break;
        } else {
            sqlite3_finalize(stmt);
            return -4;
        }
    }

    sqlite3_finalize(stmt);
    return static_cast<int>(maxCount);
}

void Sensor::setupSingleChart(QFrame *container, QLabel *placeholder,
                              ChartBundle &bundle, const QString &title,
                              const QString &colorHex, const QString &unit)
{
    if (!container) {
        return;
    }
    if (placeholder) {
        placeholder->hide();
    }

    bundle.chart = new QChart();
    bundle.chart->setTitle(title);
    bundle.chart->legend()->hide();
    bundle.chart->setMargins(QMargins(2, 2, 2, 2));
    bundle.chart->setBackgroundRoundness(0);

    bundle.series = new QLineSeries();
    QPen pen = QPen(QColor(colorHex));
    pen.setWidth(3);
    bundle.series->setPen(pen);
    bundle.chart->addSeries(bundle.series);

    /* X 轴用点数/分钟表示过去 24h：-1440 分钟（24h前）到 0 分钟（当前） */
    bundle.axisX = new QValueAxis();
    bundle.axisX->setRange(-static_cast<qreal>(kMaxTrendPoints), 0.0);
    bundle.axisX->setTickCount(5);
    bundle.axisX->setLabelFormat(QStringLiteral("%d"));
    bundle.axisX->setTitleText(QStringLiteral("相对时间(min)"));

    bundle.axisY = new QValueAxis();
    bundle.axisY->setLabelFormat(QStringLiteral("%.1f"));
    bundle.axisY->setTitleText(unit);

    bundle.chart->addAxis(bundle.axisX, Qt::AlignBottom);
    bundle.chart->addAxis(bundle.axisY, Qt::AlignLeft);
    bundle.series->attachAxis(bundle.axisX);
    bundle.series->attachAxis(bundle.axisY);

    bundle.view = new QChartView(bundle.chart);
    bundle.view->setRenderHint(QPainter::Antialiasing, true);

    if (container->layout()) {
        container->layout()->addWidget(bundle.view);
    }
}

void Sensor::initCharts()
{
    setupSingleChart(ui->chartTempContainer, ui->chartTempPlaceholder,
                     m_tempChart, QStringLiteral("温度趋势"), "#FF8A3D", QStringLiteral("°C"));
    setupSingleChart(ui->chartHumidityContainer, ui->chartHumidityPlaceholder,
                     m_humidityChart, QStringLiteral("湿度趋势"), "#3B82F6", QStringLiteral("%"));
    setupSingleChart(ui->chartLightContainer, ui->chartLightPlaceholder,
                     m_lightChart, QStringLiteral("光照趋势"), "#F5B301", QStringLiteral("lux"));
    setupSingleChart(ui->chartSmokeContainer, ui->chartSmokePlaceholder,
                     m_smokeChart, QStringLiteral("烟雾浓度趋势"), "#8B5CF6", QStringLiteral("%"));
}

template <typename Getter>
void Sensor::updateSingleSeries(ChartBundle &bundle,
                                const QVector<TrendPoint> &points,
                                Getter getter)
{
    if (!bundle.series || !bundle.axisX || !bundle.axisY || points.isEmpty()) {
        return;
    }

    QList<QPointF> xyPoints;
    xyPoints.reserve(points.size());

    bool hasMinMax = false;
    double minVal = 0.0;
    double maxVal = 0.0;

    const int n = points.size();
    for (int i = 0; i < n; ++i) {
        /* i = 0 -> -1440；i = n - 1 -> 0 */
        qreal x = -static_cast<qreal>(n - 1 - i);
        double y = getter(points[i]);
        xyPoints.append(QPointF(x, static_cast<qreal>(y)));

        if (!hasMinMax) {
            minVal = maxVal = y;
            hasMinMax = true;
        } else {
            minVal = std::min(minVal, y);
            maxVal = std::max(maxVal, y);
        }
    }

    bundle.series->replace(xyPoints);
    bundle.axisX->setRange(-static_cast<qreal>(n), 0.0);

    if (hasMinMax) {
        double margin = (maxVal - minVal) * 0.1;
        if (margin <= 1e-6) {
            margin = 1.0;
        }
        bundle.axisY->setRange(minVal - margin, maxVal + margin);
    } else {
        bundle.axisY->setRange(0.0, 10.0);
    }
}

void Sensor::refreshChartsFromDb()
{
    if (!db) {
        return;
    }

    QVector<TrendPoint> points(kMaxTrendPoints);
    int total = queryLatestTrend(db,
                                 SQLITE_SENSOR_LOG_TABLE_NAME,
                                 points.data(),
                                 kMaxTrendPoints);
    if (total < 0) {
        HubLog(HUB_LOG_ERROR, "Failed to query trend points from sqlite3", true, db);
        return;
    }

    updateSingleSeries(m_tempChart, points,
                       [](const TrendPoint &p) { return p.temperature; });
    updateSingleSeries(m_humidityChart, points,
                       [](const TrendPoint &p) { return p.humidity; });
    updateSingleSeries(m_lightChart, points,
                       [](const TrendPoint &p) { return p.intensity; });
    updateSingleSeries(m_smokeChart, points,
                       [](const TrendPoint &p) { return p.mq2_percent; });
}

Sensor::~Sensor()
{
    if (sensor_data_shared) {
        Shm_Detach(sensor_data_shared, sizeof(SensorData_t));
        sensor_data_shared = nullptr;
    }
    delete ui;
}