#include <QColor>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QSvgRenderer>
#include <QSizeF>
#include <QString>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    if (argc != 6)
        return 1;
    bool widthOk = false, heightOk = false;
    const int width = QString::fromLocal8Bit(argv[3]).toInt(&widthOk);
    const int height = QString::fromLocal8Bit(argv[4]).toInt(&heightOk);
    const QColor background(QString::fromLocal8Bit(argv[5]));
    QSvgRenderer svg(QString::fromLocal8Bit(argv[1]));
    const QSizeF viewSize = svg.viewBoxF().size();
    if (!widthOk || !heightOk || width <= 0 || height <= 0 || !background.isValid()
        || !svg.isValid() || viewSize.isEmpty())
        return 2;
    QImage image(width, height, QImage::Format_ARGB32_Premultiplied);
    image.fill(background);
    QSizeF scaled = viewSize;
    scaled.scale(QSizeF(width, height), Qt::KeepAspectRatio);
    const QRectF rect((width - scaled.width()) / 2, (height - scaled.height()) / 2,
                      scaled.width(), scaled.height());
    QPainter painter(&image);
    svg.render(&painter, rect);
    painter.end();
    return image.save(QString::fromLocal8Bit(argv[2]), "PNG") ? 0 : 3;
}
