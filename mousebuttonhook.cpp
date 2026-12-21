#include <QDebug>
#include <QCursor>
#include "mousebuttonhook.h"

#ifdef Q_OS_WIN

QList<MouseButtonHook*> MouseButtonHook::s_instances;
bool MouseButtonHook::s_hookInstalled = false;
HHOOK MouseButtonHook::s_sharedHook = nullptr;

MouseButtonHook::MouseButtonHook(int button, QObject *parent)
    : QObject(parent)
    , m_button(button)
{
    s_instances.append(this);
    install();
}

MouseButtonHook::~MouseButtonHook()
{
    s_instances.removeAll(this);
    if (s_instances.isEmpty())
        uninstall();
}

bool MouseButtonHook::isInstalled() const
{
    return s_sharedHook != nullptr;
}

void MouseButtonHook::install()
{
    if (s_sharedHook) return; // один хук на все экземпляры

    s_sharedHook = SetWindowsHookExW(WH_MOUSE_LL, hookProc, GetModuleHandleW(nullptr), 0);
    if (!s_sharedHook) {
        qWarning() << "[MouseButtonHook] Install failed:" << GetLastError();
    } else {
        s_hookInstalled = true;
        qDebug() << "[MouseButtonHook] Shared hook installed";
    }
}

void MouseButtonHook::uninstall()
{
    if (s_sharedHook) {
        UnhookWindowsHookEx(s_sharedHook);
        s_sharedHook = nullptr;
        s_hookInstalled = false;
        qDebug() << "[MouseButtonHook] Shared hook uninstalled";
    }
}

LRESULT CALLBACK MouseButtonHook::hookProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode == HC_ACTION && !s_hookInstalled && !s_instances.isEmpty()) {
        qDebug() << "[MouseButtonHook] Hook was reset by OS, reinstalling...";
        s_sharedHook = SetWindowsHookExW(WH_MOUSE_LL, hookProc, GetModuleHandleW(nullptr), 0);
        s_hookInstalled = (s_sharedHook != nullptr);
    }

    if (nCode != HC_ACTION)
        return CallNextHookEx(s_sharedHook, nCode, wParam, lParam);

    auto *ms = reinterpret_cast<MSLLHOOKSTRUCT*>(lParam);

    // Конвертируем системные координаты в Qt-координаты
    QPoint globalPos(ms->pt.x, ms->pt.y);
    QScreen* screen = QGuiApplication::screenAt(globalPos);
    //QPoint qtPos = globalPos;

    QPoint qtPos = QCursor::pos();

    if (screen) {
        qreal dpr = screen->devicePixelRatio();
        if (dpr != 1.0) {
            qtPos = QPoint(globalPos.x() / dpr, globalPos.y() / dpr);
        }
    }

    // Обработка движения мыши
    if (wParam == WM_MOUSEMOVE) {
        for (auto *hook : s_instances) {
            if (hook->m_button != 0) {
                emit hook->mouseMove(qtPos);
            }
        }
        return CallNextHookEx(s_sharedHook, nCode, wParam, lParam);
    }

    // Обрабатываем только XButton события
    if (wParam != WM_XBUTTONDOWN && wParam != WM_XBUTTONUP)
        return CallNextHookEx(s_sharedHook, nCode, wParam, lParam);

    WORD xBtn = HIWORD(ms->mouseData);

    int btn = 0;
    switch (xBtn) {
    case XBUTTON1: btn = 4; break;
    case XBUTTON2: btn = 5; break;
    case 3:        btn = 6; break;
    case 4:        btn = 7; break;
    default:       break;
    }

    if (btn != 0) {
        for (auto *hook : s_instances) {
            if (hook->m_button == btn) {
                if (wParam == WM_XBUTTONDOWN){
                    emit hook->mousePressed(qtPos);
                    emit hook->pressed();
                }
                else {
                    emit hook->mouseReleased(qtPos);
                    emit hook->released();
                }
            }
        }
    }

    return 0;
}
#else // !Q_OS_WIN

MouseButtonHook::MouseButtonHook(int button, QObject *parent)
    : QObject(parent), m_button(button)
{
    qWarning() << "[MouseButtonHook] Not supported on this platform";
}
MouseButtonHook::~MouseButtonHook() = default;
bool MouseButtonHook::isInstalled() const { return false; }

#endif // Q_OS_WIN
