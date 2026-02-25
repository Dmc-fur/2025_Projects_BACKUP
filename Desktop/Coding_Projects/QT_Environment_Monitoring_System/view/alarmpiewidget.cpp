#include "alarmpiewidget.h"
AlarmPieWidget::AlarmPieWidget(QWidget *p):QWidget(p) {
    series_ = new QPieSeries;
    chart_  = new QChart;
    chart_->addSeries(series_);
//    chart_->setTitle(QStringLiteral("报警统计"));
    chart_->legend()->setAlignment(Qt::AlignRight);

    // 让图更紧凑
    chart_->setMargins(QMargins(6,6,6,6));
    chart_->setBackgroundVisible(false);
    chart_->setPlotAreaBackgroundVisible(false);

    view_ = new QChartView(chart_);
    view_->setRenderHint(QPainter::Antialiasing);

    // 固定图表本身的大小（略小）
    view_->setFixedSize(390, 240);
    view_->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    // 饼图再缩一点 & 向左偏一点，为右侧图例腾出空间
    series_->setPieSize(0.65);   //饼图大小
    series_->setHorizontalPosition(0.45);   //控制饼图圆心在水平方向的位置

    // 包裹容器：上下弹簧，保证固定尺寸的 view 居中显示
    QWidget *chartWrap = new QWidget(this);
    QVBoxLayout *wrapLay = new QVBoxLayout(chartWrap);
    wrapLay->setContentsMargins(0,0,0,0);
    wrapLay->setSpacing(0);
    wrapLay->addStretch();
    wrapLay->addWidget(view_, 0, Qt::AlignHCenter | Qt::AlignVCenter);
    wrapLay->addStretch();

    // 根布局紧贴卡片边沿
    QHBoxLayout *rootLay = new QHBoxLayout(this);
    rootLay->setContentsMargins(0,0,0,0);
    rootLay->setSpacing(0);
    rootLay->addWidget(chartWrap);

    refresh();
}
void AlarmPieWidget::refresh() {
    QtSQLop::AlarmCounts c;
    if (!QtSQLop::queryAlarmCounts(c)) return;

    series_->clear();
    // 六扇区
    auto s1 = series_->append(QStringLiteral("温度"),         c.tempNormal);  s1->setColor(QColor("#FF3B30"));
    auto s2 = series_->append(QStringLiteral("温-严重"),     c.tempSevere);  s2->setColor(QColor("#C81E14"));
    auto s3 = series_->append(QStringLiteral("湿度"),         c.humiNormal);  s3->setColor(QColor("#007AFF"));
    auto s4 = series_->append(QStringLiteral("湿-严重"),     c.humiSevere);  s4->setColor(QColor("#004EAA"));
    auto s5 = series_->append(QStringLiteral("光照"),         c.lightNormal); s5->setColor(QColor("#FFCC00"));
    auto s6 = series_->append(QStringLiteral("光-严重"),     c.lightSevere); s6->setColor(QColor("#B38900"));

    // 让每个分片显示数值
    for (auto sl : series_->slices()) { sl->setLabelVisible(true); }
}
