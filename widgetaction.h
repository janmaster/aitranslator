#ifndef WIDGETACTION_H
#define WIDGETACTION_H

#include <QWidget>
#include <QTranslator>

#include "globals.h"

#include "ComboBoxActionList.h"
#include "restrictedkeysequenceedit.h"


namespace Ui {
class WidgetAction;
}

struct ActionParam {
    int             mouseKey = 0;
    QKeySequence    key = QKeySequence();
    QString action;
    bool    enable = false;
};

class WidgetAction : public QWidget
{
    Q_OBJECT

public:
    explicit WidgetAction(const QString&, QWidget *parent = nullptr);
    ~WidgetAction();

    void setTitle(const QString&);
    void setActionParam(ActionParam*);
    ActionParam* getActionParam() { return param; };



private:
    Ui::WidgetAction *ui;

    ActionParam* param;

public:

    ComboBoxActionList* cbActionList;
    RestrictedKeySequenceEdit* keyEdit;

    QString promptPath;
public slots:
    void updateTreeCombo() {cbActionList->update();};

public:
    void hideUi(QWidget*, bool isHidden = true);

    void setAction(const QString&);
    void setKey(const QString&);
    void setMouse(int);
    void setEnabled(bool value = true);

    QString getAction();
    QString getKey();
    int     getMouse();
    bool    getEnabled();

    void enableMouseKey(int, bool enabled = true);

signals:
    void changed();
};

#endif // WIDGETACTION_H
