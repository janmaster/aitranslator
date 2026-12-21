#ifndef FLOATINGWINDOW_H
#define FLOATINGWINDOW_H

#include <QWidget>
#include <QLayout>
#include <QLabel>
#include <QPushButton>
#include <QEvent>
#include <QMouseEvent>
#include <QTextEdit>

#include <QGraphicsDropShadowEffect>



class FloatingWindow : public QWidget
{
    Q_OBJECT
public:
    explicit FloatingWindow(QWidget *parent = nullptr);
    ~FloatingWindow();
private:
    QWidget*        bkg = nullptr;
    QVBoxLayout*    bkg_layout = nullptr;


    QVBoxLayout*    layout = nullptr;

    QHBoxLayout*    lt_title = nullptr;
    QLabel*         lblTitle = nullptr;
    QPushButton*    btn_Close = nullptr;

    QHBoxLayout*    lt_message = nullptr;
    QTextEdit*      lblMessage = nullptr;

    int             zoomFactor = 0;

private:
    QPoint  m_dragStartPosition;
    bool    m_dragging = false;

    enum ResizeDir {
        None = 0,
        TopLeft,
        Top,
        TopRight,
        Right,
        BottomRight,
        Bottom,
        BottomLeft,
        Left
    };

    bool        m_resizing = false;
    ResizeDir   m_resizeDir = None;
    QRect       m_initialGeometry;
    QPoint      m_initialMousePos;

    void updateCursor(const QPoint& pos);
    ResizeDir getResizeDirection(const QPoint& pos) const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;


public:
    QWidget* widget();

    void setTitle(const QString&);
    void setMessage(const QString&);
    int ZoomFactor();

    void zoomIn(int range = 1);
    void zoomOut(int range = 1);

    void showAt(const QPoint& cursorPos = QCursor::pos());

private slots:
    void on_closeButton();
public slots:
    void setZoomFactor(int);
    void setWindowSize(int w, int h);

signals:
    void zoomChanged(int);
    void resized(int, int);
};

#endif // FLOATINGWINDOW_H
