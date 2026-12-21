#ifndef WIDGETNETWORKPARAM_H
#define WIDGETNETWORKPARAM_H

#include <QWidget>
#include <QCompleter>


#include "llm.h"

namespace Ui {
class WidgetNetworkParam;
}

class WidgetNetworkParam : public QWidget
{
    Q_OBJECT

public:
    explicit WidgetNetworkParam(llm::NetworkParam*, QWidget *parent = nullptr);
    ~WidgetNetworkParam();

    llm::NetworkParam* networkParam;
signals:
    void changed();

private:

    Ui::WidgetNetworkParam *ui;
};

#endif // WIDGETNETWORKPARAM_H
