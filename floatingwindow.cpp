#include "floatingwindow.h"

FloatingWindow::FloatingWindow(QWidget *parent)
    : QWidget{parent}
{
    setObjectName("FloatingWindow");
    setMouseTracking(true);

    bkg = new QWidget(nullptr);
    bkg->setMouseTracking(true);
    bkg->setAttribute(Qt::WA_Hover);
    bkg->setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    bkg->setAttribute(Qt::WA_DeleteOnClose);
    bkg->setAttribute(Qt::WA_TranslucentBackground);
    bkg->setAttribute(Qt::WA_StyledBackground, true);
    bkg->setAttribute(Qt::WA_ShowWithoutActivating);

    bkg->setMinimumHeight(150);
    bkg->setMinimumWidth(450);

    bkg_layout = new QVBoxLayout(bkg);
    bkg->setLayout(bkg_layout);

    bkg_layout->addWidget(this);

    QGraphicsDropShadowEffect* shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(15);
    shadow->setColor(QColor(0, 0, 0, 80));
    shadow->setOffset(3, 3);
    this->setGraphicsEffect(shadow);
    this->setStyleSheet("background-color: white; border-radius: 6px;");

    layout = new QVBoxLayout(this);
    setLayout(layout);
    layout->setContentsMargins(0, 0, 0, 0);

    lt_title = new QHBoxLayout(this);
    lt_title->setContentsMargins(0, 0, 0, 0);

    lt_message = new QHBoxLayout(this);
    lt_message->setContentsMargins(0, 0, 0, 0);

    layout->addLayout(lt_title);
    layout->addLayout(lt_message);

    lblTitle = new QLabel("<b>Идёт перевод...</b>", this);
    lblTitle->setStyleSheet("background-color: lightgray; padding-left: 10px;");
    lblTitle->setAlignment(Qt::AlignCenter);


    btn_Close = new QPushButton(this);
    btn_Close->setFixedSize(16, 16);
    btn_Close->setIcon(QIcon::fromTheme("window-close"));
    btn_Close->setIconSize(QSize(12, 12));
    btn_Close->setFlat(true);

    connect(btn_Close, &QPushButton::clicked, this, &FloatingWindow::on_closeButton);

    lt_title->addWidget(lblTitle);
    lt_title->addWidget(btn_Close);

    lblMessage = new QTextEdit("...", this);
    lblMessage->setWordWrapMode(QTextOption::WordWrap);
    lblMessage->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    lblMessage->zoomIn(0);
    lt_message->addWidget(lblMessage);




    QString scrollbarStyle = R"(
QTextEdit {
    background-color: #ffffff;
    border: 1px solid #d1d5db;
    border-radius: 10px;
    padding: 5px;
    font-family: 'Noto Sans', 'Liberation Sans', Arial, sans-serif;
    color: #374151;
    selection-background-color: #3b82f6;
    selection-color: white;
}

QScrollBar:vertical {
    border: none;
    background: #f3f4f6;
    width: 14px;
    border-radius: 7px;
    margin: 2px 1px 2px 1px;
}

QScrollBar::handle:vertical {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
        stop: 0 #9ca3af, stop: 0.5 #6b7280, stop: 1 #9ca3af);
    border-radius: 7px;
    min-height: 40px;
}

QScrollBar::handle:vertical:hover {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
        stop: 0 #6b7280, stop: 0.5 #4b5563, stop: 1 #6b7280);
}

QScrollBar::handle:vertical:pressed {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
        stop: 0 #4b5563, stop: 0.5 #374151, stop: 1 #4b5563);
}

QScrollBar::add-line:vertical,
QScrollBar::sub-line:vertical {
    border: none;
    background: none;
    height: 0px;
}

QScrollBar::add-page:vertical,
QScrollBar::sub-page:vertical {
    background: none;
}

QScrollBar:horizontal {
    border: none;
    background: #f3f4f6;
    height: 14px;
    border-radius: 7px;
    margin: 1px 2px 1px 2px;
}

QScrollBar::handle:horizontal {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop: 0 #9ca3af, stop: 0.5 #6b7280, stop: 1 #9ca3af);
    border-radius: 7px;
    min-width: 40px;
}

QScrollBar::handle:horizontal:hover {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop: 0 #6b7280, stop: 0.5 #4b5563, stop: 1 #6b7280);
}

QScrollBar::handle:horizontal:pressed {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop: 0 #4b5563, stop: 0.5 #374151, stop: 1 #4b5563);
}

QScrollBar::add-line:horizontal,
QScrollBar::sub-line:horizontal {
    border: none;
    background: none;
    width: 0px;
}

QScrollBar::add-page:horizontal,
QScrollBar::sub-page:horizontal {
    background: none;
}
)";

    lblMessage->setStyleSheet(scrollbarStyle);

}


FloatingWindow::~FloatingWindow(){
    if (bkg && bkg->isVisible()) {
        bkg->close();
    }
}

void FloatingWindow::on_closeButton(){
    bkg->close();
}

bool FloatingWindow::eventFilter(QObject *watched, QEvent *event){
    static int i = 0;
    if (watched == lblTitle) {
        if (event->type() == QEvent::MouseButtonPress) {
            QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
            if (mouseEvent->button() == Qt::LeftButton) {
                m_dragStartPosition = mouseEvent->globalPosition().toPoint() - bkg->frameGeometry().topLeft();
                m_dragging = true;
                return 1;
            }
        }
        else if (event->type() == QEvent::MouseMove) {
            QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
            if (m_dragging && (mouseEvent->buttons() & Qt::LeftButton)) {
                bkg->move(mouseEvent->globalPosition().toPoint() - m_dragStartPosition);
                return 1;
            }
        }
        else if (event->type() == QEvent::MouseButtonRelease) {
            QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
            if (mouseEvent->button() == Qt::LeftButton) {
                m_dragging = false;
                return 1;
            }
        }
        else if (event->type() == QEvent::Wheel) {
            QWheelEvent* we = static_cast<QWheelEvent*>(event);
            int dy = we->angleDelta().y();
            if (dy == 0) dy = we->angleDelta().x();   // на случай горизонтального колеса

            const qreal step = 0.05;
            qreal op = bkg->windowOpacity() + (dy > 0 ? step : -step);
            op = qBound(0.15, op, 1.0);               // не даём стать полностью невидимым
            bkg->setWindowOpacity(op);
            return true;
        }
    }
    else if(watched == bkg){
        if (event->type() == QEvent::MouseMove) {
            QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
            updateCursor(mouseEvent->pos());

            if(m_resizing){
                QPoint delta = mouseEvent->globalPosition().toPoint() - m_initialMousePos;
                QRect geo = m_initialGeometry;

                int minWidth = bkg->minimumWidth();
                int minHeight = bkg->minimumHeight();

                switch (m_resizeDir) {
                case TopLeft:
                    geo.setTopLeft(geo.topLeft() + delta);
                    break;
                case Top:
                    geo.setTop(geo.top() + delta.y());
                    break;
                case TopRight:
                    geo.setTop(geo.top() + delta.y());
                    geo.setRight(geo.right() + delta.x());
                    break;
                case Right:
                    geo.setRight(geo.right() + delta.x());
                    break;
                case BottomRight:
                    geo.setBottomRight(geo.bottomRight() + delta);
                    break;
                case Bottom:
                    geo.setBottom(geo.bottom() + delta.y());
                    break;
                case BottomLeft:
                    geo.setBottom(geo.bottom() + delta.y());
                    geo.setLeft(geo.left() + delta.x());
                    break;
                case Left:
                    geo.setLeft(geo.left() + delta.x());
                    break;
                case None:
                    break;
                }
                if (geo.width() >= minWidth && geo.height() >= minHeight) {
                    bkg->setGeometry(geo);
                }
            }
            updateCursor(mouseEvent->pos());
            return 1;
        }
        else if(event->type() == QEvent::MouseButtonPress){
            QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
            if(mouseEvent->button() == Qt::LeftButton) {
                m_resizeDir = getResizeDirection(mouseEvent->pos());
                m_resizing = true;
                m_initialGeometry = bkg->geometry();
                m_initialMousePos = mouseEvent->globalPosition().toPoint();
                return 1;
            }
        }
        else if(event->type() == QEvent::MouseButtonRelease){
            QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
            if(mouseEvent->button() == Qt::LeftButton) {
                m_resizing = false;
                m_resizeDir = None;
                unsetCursor();
                emit resized(bkg->geometry().width(), bkg->geometry().height());
                return 1;
            }
        }
    }
    else if(watched == lblMessage){
        if (event->type() == QEvent::Wheel)
        {
            QWheelEvent *wheelEvent = static_cast<QWheelEvent*>(event);
            if (wheelEvent->modifiers() & Qt::ControlModifier)
            {
                QPoint angleDelta = wheelEvent->angleDelta();
                if (!angleDelta.isNull())
                {
                    if (angleDelta.y() > 0){
                        zoomIn();

                    }else if (angleDelta.y() < 0) {
                        zoomOut();
                    }
                }
                else if (!angleDelta.x() == false)
                {
                    if (angleDelta.x() > 0)
                        zoomIn();
                    else if (angleDelta.x() < 0)
                        zoomOut();
                }
                return true;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

FloatingWindow::ResizeDir FloatingWindow::getResizeDirection(const QPoint& pos) const
{
    const int margin = 8;

    int x = pos.x();
    int y = pos.y();
    int w = width();
    int h = height();

    bool left   = (x <= margin);
    bool right  = (x >= w - margin);
    bool top    = (y <= 30);
    bool bottom = (y >= h - margin);

    if (top && left)        return None;
    if (top && right)       return None;
    if (bottom && left)     return BottomLeft;
    if (bottom && right)    return BottomRight;
    if (left)               return Left;
    if (right)              return Right;
    if (top)                return None;
    if (bottom)             return Bottom;
    return None;
}

void FloatingWindow::updateCursor(const QPoint& pos)
{
    switch (getResizeDirection(pos)) {
    case TopLeft: case BottomRight: setCursor(Qt::SizeFDiagCursor); break;
    case TopRight: case BottomLeft: setCursor(Qt::SizeBDiagCursor); break;
    case Left: case Right:              setCursor(Qt::SizeHorCursor); break;
    case Top: case Bottom:              setCursor(Qt::SizeVerCursor); break;
    default:                            unsetCursor(); break;
    }
}

QWidget* FloatingWindow::widget(){
    return bkg;
}

void FloatingWindow::setTitle(const QString& value){
    lblTitle->setText(value);
}

void FloatingWindow::setMessage(const QString& value){
   // lblMessage->setText(value);
    QString val = value;
    if (val.startsWith("```html")) {
       val = val.mid(7); // убрать "```html"
    }
    if (val.endsWith("```")) {
       val.chop(3);
    }
    lblMessage->setHtml(val);
}

void FloatingWindow::setZoomFactor(int range){
    if(range>0){
        lblMessage->zoomIn(abs(range));
    }else if(range<0) {
        lblMessage->zoomOut(abs(range));
    }
    zoomFactor = range;
}

int FloatingWindow::ZoomFactor(){
    return zoomFactor;
}

void FloatingWindow::zoomIn(int range) {
    lblMessage->zoomIn(range);
    zoomFactor += range;
    emit zoomChanged(zoomFactor);
}

void FloatingWindow::zoomOut(int range) {
    lblMessage->zoomOut(range);
    zoomFactor -= range;
    emit zoomChanged(zoomFactor);
}

void FloatingWindow::showAt(const QPoint& cursorPos)
{
    QScreen* scr = QGuiApplication::screenAt(cursorPos);
    if (!scr) scr = QGuiApplication::primaryScreen();

    QSize sz = bkg->size();      // пользовательский размер — НЕ меняем
    int x = cursorPos.x();
    int y = cursorPos.y();

    if (scr) {
        QRect a = scr->availableGeometry();
        // вылезает за правый/нижний край — прижимаем к нему
        if (x + sz.width()  > a.x() + a.width())  x = a.x() + a.width()  - sz.width();
        if (y + sz.height() > a.y() + a.height()) y = a.y() + a.height() - sz.height();
        // вылезает за левый/верхний (если окно больше экрана) — прижимаем к нему
        if (x < a.x()) x = a.x();
        if (y < a.y()) y = a.y();
    }


    bkg->move(x, y);
    bkg->show();

    lblTitle->installEventFilter(this);
    bkg->installEventFilter(this);
    lblMessage->installEventFilter(this);


}



void FloatingWindow::setWindowSize(int w, int h) {
    bkg->resize(w, h);
}
