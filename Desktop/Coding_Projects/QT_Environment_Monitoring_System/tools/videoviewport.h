#ifndef VIDEOVIEWPORT_H
#define VIDEOVIEWPORT_H

#include <QWidget>
#include <QMargins>

class VideoViewport : public QWidget {
    Q_OBJECT
public:
    enum class Mode { Quad, Single };

    explicit VideoViewport(QWidget* videoBody, QWidget* parent=nullptr);

    // 设置两种模式下的“方框尺寸 + 外边距”
    void setQuadBox(const QSize& size, const QMargins& margins);
    void setSingleBox(const QSize& size, const QMargins& margins);

    // 切换模式时调用
    void applyMode(Mode m);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

private:
    QWidget*     body_ = nullptr;     // 内部视频体（LiveCameraTile / DemoVideoTile）
    QWidget*     frame_ = nullptr;    // 固定方框
    QSize        quadSize_, singleSize_;
    QMargins     quadMargins_{0,0,0,0}, singleMargins_{0,0,0,0};
    Mode         mode_ = Mode::Quad;

    static QSize boxWithMargins(const QSize& box, const QMargins& mg);
};

#endif // VIDEOVIEWPORT_H
