#include "videoviewport.h"
#include <QVBoxLayout>
#include <QSizePolicy>

VideoViewport::VideoViewport(QWidget* videoBody, QWidget* parent)
    : QWidget(parent), body_(videoBody)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0,0,0,0);
    root->setSpacing(0);

    frame_ = new QWidget(this);
    auto *inner = new QVBoxLayout(frame_);
    inner->setContentsMargins(0,0,0,0);
    inner->setSpacing(0);

    // body_ 跟随方框大小缩放
    body_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    inner->addWidget(body_, 1);

    // Viewport 自身交给布局时，保持固定大小（避免挤压左列）
    this->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    root->addWidget(frame_, 0, Qt::AlignLeft | Qt::AlignTop);
}

void VideoViewport::setQuadBox(const QSize& size, const QMargins& margins) {
    quadSize_ = size; quadMargins_ = margins;
    if (mode_ == Mode::Quad) applyMode(mode_);
}
void VideoViewport::setSingleBox(const QSize& size, const QMargins& margins) {
    singleSize_ = size; singleMargins_ = margins;
    if (mode_ == Mode::Single) applyMode(mode_);
}

QSize VideoViewport::boxWithMargins(const QSize& box, const QMargins& mg) {
    return QSize(box.width() + mg.left() + mg.right(),
                 box.height() + mg.top() + mg.bottom());
}

void VideoViewport::applyMode(Mode m)
{
    mode_ = m;
    const QSize    box = (m==Mode::Quad) ? quadSize_ : singleSize_;
    const QMargins mg  = (m==Mode::Quad) ? quadMargins_ : singleMargins_;

    // 固定方框大小
    frame_->setFixedSize(box);

    // 设置内边距（决定位置）
    if (auto *root = qobject_cast<QVBoxLayout*>(layout())) {
        root->setContentsMargins(mg);
    }

    // 固定 Viewport 总大小（避免撑爆外层布局）
    this->setFixedSize(boxWithMargins(box, mg));
}

QSize VideoViewport::sizeHint() const {
    const QSize box = (mode_==Mode::Quad)?quadSize_:singleSize_;
    const QMargins mg = (mode_==Mode::Quad)?quadMargins_:singleMargins_;
    return boxWithMargins(box, mg);
}
QSize VideoViewport::minimumSizeHint() const { return sizeHint(); }
