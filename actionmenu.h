#ifndef ACTIONMENU_H
#define ACTIONMENU_H

#include <QObject>
#include <QMenu>
#include <QAction>
#include <QDir>
#include <QFile>
#include <QPixmap>

#include "llm.h"

class ActionMenu : public QObject
{
    Q_OBJECT
public:
    explicit ActionMenu(QObject *parent = nullptr);
    ActionMenu(const QString&, QObject *parent = nullptr);


    ~ActionMenu();
public:
    void setPath(const QString& path){ m_path = path; }

    QPixmap pix;
public:
    const QString& getPath(const QString& path) const { return m_path; }


    void build();

private slots:

public slots:
    void show();


public:
    void parsePrompt(const QString&);

signals:
    void triggered(llm::RequestParam);




private:
    QString m_path;
    QMenu*  m_menu;
};



#endif // ACTIONMENU_H
