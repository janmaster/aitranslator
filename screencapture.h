#ifndef SCREENCAPTURE_H
#define SCREENCAPTURE_H

#include <QWidget>
#include <QPainter>
#include <QPixmap>
#include <QScreen>
#include <QGuiApplication>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QBuffer>
#include <QTimer>

#include <QWidget>
#include <QPixmap>
#include <QScreen>
#include <QColor>
#include <QRect>
#include <QPoint>

class QMouseEvent;
class QKeyEvent;
class QPaintEvent;
class QShowEvent;

class ScreenCapture : public QWidget
{
    Q_OBJECT

public:
    enum ImageFormat {
        FORMAT_PNG,
        FORMAT_JPG,
        FORMAT_BMP
    };

    explicit ScreenCapture(QWidget *parent = nullptr);
    ~ScreenCapture() override = default;

    QPixmap getSelectedArea() const;
    QString getSelectedAreaBase64(ImageFormat format = FORMAT_PNG, int quality = 85) const;
    static QString pixmapToBase64(const QPixmap &pixmap,
                                  ImageFormat format = FORMAT_PNG,
                                  int quality = 85);

    void setSelectionColor(const QColor &color);
    void setBackgroundOpacity(int opacity); // 0-255
    void setScreenshotOnly(bool screenshotOnly);

public slots:
    void startCapture();
    void cancelCapture();

signals:
    void captureFinished(const QString &base64Image);
    void captureScreenshot(const QPixmap &screen);
    void captureCancelled();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    QRect normalizedSelection() const;
    void finishCapture();
    void resetState();

    // Текущий монитор, на котором открыт виджет
    QScreen *m_screen = nullptr;

    // Состояние выделения (в координатах виджета = координатах монитора)
    QPoint m_startPoint;
    QPoint m_currentPoint;
    QRect  m_selectionRect;
    bool   m_isSelecting = false;

    // Настройки отображения
    QColor m_selectionColor  = QColor(0, 200, 255);
    QColor m_backgroundColor = QColor(0, 0, 0, 150);
    int    m_selectionBorderWidth = 2;

    // Режим работы
    bool m_screenshotOnly = false;
};

#endif // SCREENCAPTURE_H
