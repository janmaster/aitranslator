#include "screencapture.h"

#include <QGuiApplication>
#include <QCursor>
#include <QPainter>
#include <QPen>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QPaintEvent>
#include <QBuffer>
#include <QDebug>

ScreenCapture::ScreenCapture(QWidget *parent)
    : QWidget(parent)
{
    setWindowFlags(Qt::FramelessWindowHint |
                   Qt::WindowStaysOnTopHint |
                   Qt::Tool);

    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_DeleteOnClose);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
}

// ---------- Настройки ----------

void ScreenCapture::setSelectionColor(const QColor &color)
{
    m_selectionColor = color;
    if (isVisible()) update();
}

void ScreenCapture::setBackgroundOpacity(int opacity)
{
    int alpha = qBound(0, opacity, 255);
    m_backgroundColor = QColor(0, 0, 0, alpha);
    if (isVisible()) update();
}

void ScreenCapture::setScreenshotOnly(bool screenshotOnly)
{
    m_screenshotOnly = screenshotOnly;
}

// ---------- Запуск / отмена ----------

void ScreenCapture::startCapture()
{
    // 1. Определяем монитор под курсором
    const QPoint cursorPos = QCursor::pos();
    m_screen = QGuiApplication::screenAt(cursorPos);
    if (!m_screen)
        m_screen = QGuiApplication::primaryScreen();
    if (!m_screen) {
        qWarning() << "ScreenCapture: no screen available";
        emit captureCancelled();
        deleteLater();
        return;
    }

    // 2. Растягиваем виджет на весь этот монитор
    const QRect screenGeom = m_screen->geometry();
    setGeometry(screenGeom);

    // 3. Сбрасываем состояние
    resetState();

    // 4. Показываем окно (именно show, не showFullScreen —
    //    showFullScreen может ограничить окно primary-монитором в некоторых WM)
    show();
    raise();
    activateWindow();
    setFocus(Qt::ActiveWindowFocusReason);
}

void ScreenCapture::cancelCapture()
{
    emit captureCancelled();
    close();
}

void ScreenCapture::resetState()
{
    m_startPoint     = QPoint();
    m_currentPoint   = QPoint();
    m_selectionRect  = QRect();
    m_isSelecting    = false;
}

// ---------- Мышь ----------

void ScreenCapture::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_startPoint    = event->pos();
        m_currentPoint  = m_startPoint;
        m_selectionRect = QRect(m_startPoint, QSize());
        m_isSelecting   = true;
        update();
    }
}

void ScreenCapture::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_isSelecting) {
        // Перерисовка для кастомного курсора / подсказок, если надо
        update();
        return;
    }
    m_currentPoint = event->pos();

    const int x1 = qMin(m_startPoint.x(), m_currentPoint.x());
    const int y1 = qMin(m_startPoint.y(), m_currentPoint.y());
    const int x2 = qMax(m_startPoint.x(), m_currentPoint.x());
    const int y2 = qMax(m_startPoint.y(), m_currentPoint.y());
    m_selectionRect = QRect(x1, y1, x2 - x1, y2 - y1);

    update();
}

void ScreenCapture::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || !m_isSelecting)
        return;

    m_isSelecting = false;
    update();

    // Игнорируем слишком маленькие выделения
    if (m_selectionRect.width() < 4 || m_selectionRect.height() < 4) {
        resetState();
        return;
    }

    finishCapture();
}

// ---------- Клавиатура ----------

void ScreenCapture::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Escape:
        cancelCapture();
        break;

    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (!m_selectionRect.isEmpty())
            finishCapture();
        break;

    case Qt::Key_Space:
        resetState();
        update();
        break;

    default:
        QWidget::keyPressEvent(event);
    }
}

// ---------- Отрисовка ----------

void ScreenCapture::paintEvent(QPaintEvent * /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);

    // 1. Полупрозрачный фон на весь виджет
    painter.fillRect(rect(), m_backgroundColor);

    const QRect sel = normalizedSelection();

    // Подсказка внизу экрана (всегда показывается)
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 200));
    QFont f = painter.font();
    f.setPointSize(11);
    painter.setFont(f);
    QFontMetrics fm(f);

    QString hint = sel.isEmpty()
                       ? QStringLiteral("Выделите область мышью | Esc — отмена | Enter — подтвердить")
                       : QStringLiteral("Enter — подтвердить | Space — сброс | Esc — отмена");

    QRect hintRect = fm.boundingRect(hint);
    hintRect.adjust(-15, -8, 15, 8);
    hintRect.moveBottomLeft(QPoint(rect().center().x() - hintRect.width() / 2, rect().bottom() - 30));

    painter.drawRect(hintRect);
    painter.setPen(Qt::white);
    painter.drawText(hintRect, Qt::AlignCenter, hint);

    if (sel.isEmpty()) {
        return;
    }

    // 2. "Окно" — вырезанная область остаётся без затемнения
    QRegion darkRegion(rect());
    darkRegion -= QRegion(sel);
    painter.setClipRegion(darkRegion);
    painter.fillRect(rect(), QColor(0, 0, 0, 60));
    painter.setClipping(false);

    // 3. Рамка выделения
    QPen pen(m_selectionColor, m_selectionBorderWidth);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(sel.adjusted(0, 0, -1, -1));

    // 4. Угловые ручки
    painter.setPen(QPen(m_selectionColor, 1));
    painter.setBrush(Qt::white);
    const int r = 4;
    const QPoint corners[4] = {
        sel.topLeft(), sel.topRight(),
        sel.bottomLeft(), sel.bottomRight()
    };
    for (const QPoint &c : corners)
        painter.drawEllipse(c, r, r);

    // 5. Размеры выделения (WxH)
    const QString sizeText = QStringLiteral("%1 × %2")
                                 .arg(sel.width())
                                 .arg(sel.height());

    QRect textRect = fm.boundingRect(sizeText);
    textRect.adjust(-6, -3, 6, 3);

    QPoint anchor = sel.bottomRight() + QPoint(8, 8);
    textRect.moveTopLeft(anchor);
    if (textRect.right() > rect().right())
        textRect.moveTopRight(sel.bottomLeft() - QPoint(8, -8));
    if (textRect.bottom() > rect().bottom())
        textRect.moveBottomLeft(sel.topRight() + QPoint(8, -8));

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 200));
    painter.drawRect(textRect);
    painter.setPen(Qt::white);
    painter.drawText(textRect, Qt::AlignCenter, sizeText);
}

QRect ScreenCapture::normalizedSelection() const
{
    return m_selectionRect.normalized();
}

// ---------- Захват ----------

void ScreenCapture::finishCapture()
{
    const QRect sel = normalizedSelection();
    if (sel.isEmpty() || !m_screen) {
        emit captureCancelled();
        close();
        return;
    }

    // Прячем окно, чтобы оно не попало в скриншот
    hide();
    // Даём WM время скрыть окно
    QGuiApplication::processEvents();

    QPixmap shot = m_screen->grabWindow(0);
    if (shot.isNull()) {
        qWarning() << "ScreenCapture: grabWindow failed";
        emit captureCancelled();
        deleteLater();
        return;
    }

    // Координаты sel — в пределах этого экрана, в логических пикселях.
    // Масштабируем в физические с учётом DPR.
    const qreal dpr = shot.devicePixelRatio();
    QRect physical(
        qRound(sel.x()      * dpr),
        qRound(sel.y()      * dpr),
        qRound(sel.width()  * dpr),
        qRound(sel.height() * dpr)
        );
    physical &= shot.rect();

    QPixmap cropped = shot.copy(physical);

    if (m_screenshotOnly) {
        emit captureScreenshot(cropped);
    } else {
        emit captureFinished(pixmapToBase64(cropped));
    }

    deleteLater();
}

QPixmap ScreenCapture::getSelectedArea() const
{
    if (m_selectionRect.isEmpty() || !m_screen)
        return {};

    const QRect sel = normalizedSelection();
    QPixmap shot = m_screen->grabWindow(0);
    if (shot.isNull()) return {};

    const qreal dpr = shot.devicePixelRatio();
    QRect physical(
        qRound(sel.x()      * dpr),
        qRound(sel.y()      * dpr),
        qRound(sel.width()  * dpr),
        qRound(sel.height() * dpr)
        );
    physical &= shot.rect();
    return shot.copy(physical);
}

QString ScreenCapture::getSelectedAreaBase64(ImageFormat format, int quality) const
{
    return pixmapToBase64(getSelectedArea(), format, quality);
}

QString ScreenCapture::pixmapToBase64(const QPixmap &pixmap,
                                      ImageFormat format,
                                      int quality)
{
    if (pixmap.isNull()) return {};

    const char *fmt = "PNG";
    switch (format) {
    case FORMAT_JPG: fmt = "JPG"; break;
    case FORMAT_BMP: fmt = "BMP"; break;
    case FORMAT_PNG:
    default:         fmt = "PNG"; break;
    }

    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    if (!pixmap.save(&buffer, fmt, quality)) {
        qWarning() << "ScreenCapture: pixmap save failed";
        return {};
    }
    return QString::fromLatin1(bytes.toBase64());
}
