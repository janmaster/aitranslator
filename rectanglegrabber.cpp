#include "rectanglegrabber.h"

RectangleGrabber::RectangleGrabber(QPoint pos, QWidget *parent)
    : QWidget{parent}
{
    setWindowFlags(Qt::FramelessWindowHint |
                   Qt::WindowStaysOnTopHint |
                   Qt::Tool);

    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_DeleteOnClose);


    m_start_pos = pos;
    m_current_pos = pos;
    m_selectionRect = QRect(pos, QSize());

    m_screen = QGuiApplication::screenAt(m_start_pos);
    if (!m_screen)
        m_screen = QGuiApplication::primaryScreen();
    if (!m_screen) {
        qWarning() << "ScreenCapture: no screen available";
        emit captureCancelled();
        deleteLater();
        return;
    }
    const QRect screenGeom = m_screen->geometry();
    setGeometry(screenGeom);
    show();
    raise();
    activateWindow();

}


void RectangleGrabber::on_move(QPoint pos){
    m_current_pos = pos;
    const int x1 = qMin(m_start_pos.x(), m_current_pos.x());
    const int y1 = qMin(m_start_pos.y(), m_current_pos.y());
    const int x2 = qMax(m_start_pos.x(), m_current_pos.x());
    const int y2 = qMax(m_start_pos.y(), m_current_pos.y());
    m_selectionRect = QRect(x1, y1, x2 - x1, y2 - y1);

    // === ОТЛАДКА ===
    QRect norm = normalizedSelection();
    qDebug() << "pos:" << pos
             << "| selectionRect:" << m_selectionRect
             << "| normalized:" << norm
             << "| widget geometry:" << geometry()
             << "| cursor global:" << QCursor::pos();
    // === КОНЕЦ ОТЛАДКИ ===

    update();
}

void RectangleGrabber::on_finish(QPoint pos){
    m_current_pos = pos;
    const int x1 = qMin(m_start_pos.x(), m_current_pos.x());
    const int y1 = qMin(m_start_pos.y(), m_current_pos.y());
    const int x2 = qMax(m_start_pos.x(), m_current_pos.x());
    const int y2 = qMax(m_start_pos.y(), m_current_pos.y());
    m_selectionRect = QRect(x1, y1, x2 - x1, y2 - y1);

    const QRect sel = normalizedSelection();
    if (sel.width() < 4 || sel.height() < 4 || !m_screen) {
        emit captureCancelled();
        close();
        return;
    }
    hide();
    QGuiApplication::processEvents();
    QPixmap shot = m_screen->grabWindow(0);
    if (shot.isNull()) {
        qWarning() << "ScreenCapture: grabWindow failed";
        emit captureCancelled();
        close();
        return;
    }
    const qreal dpr = shot.devicePixelRatio();
    QRect physical(
        qRound(sel.x()      * dpr),
        qRound(sel.y()      * dpr),
        qRound(sel.width()  * dpr),
        qRound(sel.height() * dpr)
        );
    physical &= shot.rect();
    QPixmap cropped = shot.copy(physical);
    emit captureFinished(cropped);
    close();
    deleteLater();
    qDebug()<<"on_finish";
}

void RectangleGrabber::paintEvent(QPaintEvent * /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);

    painter.fillRect(rect(), m_backgroundColor);

    const QRect sel = normalizedSelection();

    if (sel.width() < 2 || sel.height() < 2) {
        return;
    }

    QFont f = painter.font();
    f.setPointSize(11);
    painter.setFont(f);
    QFontMetrics fm(f);

    QRegion darkRegion(rect());
    darkRegion -= QRegion(sel);
    painter.setClipRegion(darkRegion);
    painter.fillRect(rect(), QColor(0, 0, 0, 60));
    painter.setClipping(false);

    QPen pen(m_selectionColor, m_selectionBorderWidth);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(sel.adjusted(0, 0, -1, -1));

    painter.setPen(QPen(m_selectionColor, 1));
    painter.setBrush(Qt::white);
    const int r = 4;
    const QPoint corners[4] = {
        sel.topLeft(), sel.topRight(),
        sel.bottomLeft(), sel.bottomRight()
    };
    for (const QPoint &c : corners)
        painter.drawEllipse(c, r, r);

    const QString sizeText = QStringLiteral("%1 × %2")
                                 .arg(sel.width())
                                 .arg(sel.height());

    QRect textRect = fm.boundingRect(sizeText);
    textRect.adjust(-6, -3, 6, 3);

    QPoint anchor = sel.bottomRight() + QPoint(8, 8);
    textRect.moveTopLeft(anchor);
    if (textRect.right() > rect().right())
        textRect.moveTopRight(sel.bottomLeft()- QPoint(8, -8));
    if (textRect.bottom() > rect().bottom())
        textRect.moveBottomLeft(sel.topRight() + QPoint(8, -8));

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 200));
    painter.drawRect(textRect);
    painter.setPen(Qt::white);
    painter.drawText(textRect, Qt::AlignCenter, sizeText);
}

QRect RectangleGrabber::normalizedSelection() const
{
    QRect sel = m_selectionRect.normalized();
    QPoint localTopLeft = mapFromGlobal(sel.topLeft());
    QPoint localBottomRight = mapFromGlobal(sel.bottomRight());
    return QRect(localTopLeft, localBottomRight).normalized();
}
