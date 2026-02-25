#ifndef MYITEM_H
#define MYITEM_H

#include <QObject>
#include <QGraphicsItem>
#include <QPixmap>
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QWidget>
#include <QSizeF>

class MyItem : public QObject, public QGraphicsItem
{
    Q_OBJECT
public:
    // maxSize：限制图片在场景中的最大宽高，等比例缩放到不超过该尺寸
    explicit MyItem(const QString& path,
                    int status,
                    const QSizeF& maxSize,
                    QObject* parent = nullptr);

    QRectF boundingRect() const override;
    void paint(QPainter* painter,
               const QStyleOptionGraphicsItem* option,
               QWidget* widget = nullptr) override;

private:
    int     m_status {0};
    QPixmap m_img;
    QSizeF  m_drawSize {32, 32}; // 实际绘制尺寸（按比例缩放后）
};

#endif // MYITEM_H
