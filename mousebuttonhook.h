#ifndef MOUSEBUTTONHOOK_H
#define MOUSEBUTTONHOOK_H

#include <QObject>
#include <QPoint>
#include <QScreen>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

class MouseButtonHook : public QObject
{
    Q_OBJECT

public:
    // button: 4=XButton1, 5=XButton2, 6=XButton3, 7=XButton4
    explicit MouseButtonHook(int button, QObject *parent = nullptr);
    ~MouseButtonHook() override;

    int button() const { return m_button; }
    bool isInstalled() const;

signals:
    void pressed();
    void released();

    void mousePressed(QPoint);
    void mouseMove(QPoint);
    void mouseReleased(QPoint);

private:



private:
#ifdef Q_OS_WIN
    static LRESULT CALLBACK hookProc(int nCode, WPARAM wParam, LPARAM lParam);
    void install();
    void uninstall();

    HHOOK m_hook = nullptr;
    int   m_button;

    // Все активные экземпляры для диспетчеризации в статическом callback
    static QList<MouseButtonHook*> s_instances;
    static bool s_hookInstalled;
    static HHOOK s_sharedHook;
#endif
};

#endif // MOUSEBUTTONHOOK_H
