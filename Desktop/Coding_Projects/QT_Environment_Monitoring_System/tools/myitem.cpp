#include "myitem.h"

MyItem::MyItem(const QString& path, int status, const QSizeF& maxSize, QObject* parent)
    : QObject(parent), QGraphicsItem(), m_status(status)
{
    m_img.load(path);

    if (!m_img.isNull()) {
        // 计算等比例缩放系数（不放大，只缩小）
        const qreal w = m_img.width();
        const qreal h = m_img.height();
        qreal sx = (maxSize.width()  > 0) ? (maxSize.width()  / w) : 1.0;
        qreal sy = (maxSize.height() > 0) ? (maxSize.height() / h) : 1.0;
        qreal s  = qMin(sx, sy);
        s = qMin<qreal>(s, 1.0); // 不放大

        m_drawSize = QSizeF(w * s, h * s);
    }
}

QRectF MyItem::boundingRect() const
{
    return QRectF(-m_drawSize.width() / 2.0,
                  -m_drawSize.height() / 2.0,
                   m_drawSize.width(),
                   m_drawSize.height());
}

void MyItem::paint(QPainter* painter,
                   const QStyleOptionGraphicsItem* /*option*/,
                   QWidget* /*widget*/)
{
    if (m_img.isNull()) {
        painter->setBrush(Qt::red);
        painter->drawRect(boundingRect());
        return;
    }

    // 按 m_drawSize 在本地坐标系中心绘制，保持原图比例
    const QRectF target(-m_drawSize.width() / 2.0,
                        -m_drawSize.height() / 2.0,
                         m_drawSize.width(),
                         m_drawSize.height());
    painter->drawPixmap(target, m_img, m_img.rect());
}
