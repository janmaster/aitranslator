#ifndef RECTANGLEGRABBER_H
#define RECTANGLEGRABBER_H

#include <QObject>
#include <QWidget>
#include <QPoint>
#include <QGuiApplication>
#include <QScreen>
#include <QPainter>

class RectangleGrabber : public QWidget
{
    Q_OBJECT
public:
    explicit RectangleGrabber(QPoint, QWidget *parent = nullptr);


protected:
    void paintEvent(QPaintEvent * /*event*/) override;

public slots:
    void on_move(QPoint);
    void on_finish(QPoint);

signals:
    void captureCancelled();
    void captureFinished(QPixmap);
private:
    QRect normalizedSelection() const;

private:
    QScreen *m_screen = nullptr;

    QPoint m_start_pos;
    QPoint m_current_pos;
    QRect  m_selectionRect;

    QColor m_selectionColor  = QColor(0, 200, 255);
    QColor m_backgroundColor = QColor(0, 0, 0, 150);
    int    m_selectionBorderWidth = 2;

private:
};

#endif // RECTANGLEGRABBER_H
