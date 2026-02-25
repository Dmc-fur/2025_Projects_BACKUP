#ifndef ALARMPIEWIDGET_H
#define ALARMPIEWIDGET_H

#include <QWidget>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QHBoxLayout>
#include "data/QtSQLop.h"
QT_CHARTS_USE_NAMESPACE

class AlarmPieWidget : public QWidget {
    Q_OBJECT
public:
    explicit AlarmPieWidget(QWidget* parent=nullptr);
public slots:
    void refresh(); // 从数据库聚合并重绘
private:
    QChartView *view_{nullptr};
    QChart     *chart_{nullptr};
    QPieSeries *series_{nullptr};
};

#endif // ALARMPIEWIDGET_H
