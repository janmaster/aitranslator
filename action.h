#ifndef ACTION_H
#define ACTION_H

#include <QObject>
#include <QSettings>
#include <QPixmap>

#include "QHotkey/qhotkey.h"
#include "mousebuttonhook.h"
#include "widgetaction.h"
#include "screencapture.h"
#include "rectanglegrabber.h"
#include "actionmenu.h"
#include "llm.h"

class Action : public QObject
{
    Q_OBJECT
public:
    explicit Action(WidgetAction* wdg, QObject *parent = nullptr);

public slots:
    virtual void start_Hook();
// *****************************************
    virtual void on_triggered();
    virtual void on_ImageGrabbed(const QPixmap&);

protected:
    inline void releaseKeyHook();
    inline void releaseMouseHook();
    void releaseHooks();
signals:
    void send(QString, QString);
    void errorOccurred(QString);
protected:
    WidgetAction*       wdg;
    QHotkey*            m_keyHook;
    MouseButtonHook*    m_mouseHook;

};


class ActionGlobSelection : public Action {
    Q_OBJECT
public:
    explicit ActionGlobSelection(WidgetAction* wdg, QObject *parent = nullptr);


public slots:
    void start_Hook() override;

private slots:
    void on_pressed(const QPoint&);

private:
    RectangleGrabber*   m_rectangleGrabber;

};



#endif // ACTION_H
