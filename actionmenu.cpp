#include "actionmenu.h"

ActionMenu::ActionMenu(QObject* parent)
    : ActionMenu(QString(), parent)
{
}

ActionMenu::ActionMenu(const QString& path, QObject* parent)
    : QObject(parent)
    , m_path(path)
    , m_menu(new QMenu)
{
    connect(m_menu, &QMenu::triggered, this, [this](QAction* action) {
        const QString filePath = action->data().toString();
        if (!filePath.isEmpty()) parsePrompt(filePath);
    });

    connect(m_menu, &QMenu::aboutToHide, this, [this]() {
        this->deleteLater();
    });
}

ActionMenu::~ActionMenu(){
    delete m_menu;
}

void ActionMenu::show(){
    build();
    m_menu->exec(QCursor::pos());
}

void ActionMenu::build() {
    m_menu->clear();

    QDir dir(m_path);
    if (!dir.exists()) return;

    bool hasSubMenus = false;
    const QFileInfoList dirs = dir.entryInfoList(
        QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::IgnoreCase);

    for (const QFileInfo& di : dirs) {
        const QFileInfoList files = QDir(di.absoluteFilePath()).entryInfoList(
            {QStringLiteral("*.txt")}, QDir::Files, QDir::Name | QDir::IgnoreCase);

        if (files.isEmpty()) continue;

        QMenu* sub = m_menu->addMenu(di.fileName());
        for (const QFileInfo& fi : files) {
            QAction* act = sub->addAction(fi.completeBaseName());
            act->setData(fi.absoluteFilePath());
        }
        hasSubMenus = true;
    }

    const QFileInfoList files = dir.entryInfoList(
        {QStringLiteral("*.txt")}, QDir::Files, QDir::Name | QDir::IgnoreCase);

    if (hasSubMenus && !files.isEmpty()) m_menu->addSeparator();

    for (const QFileInfo& fi : files) {
        QAction* act = m_menu->addAction(fi.completeBaseName());
        act->setData(fi.absoluteFilePath());
    }

}

void ActionMenu::parsePrompt(const QString& text) {
    llm::RequestParam p;
    p.load(text);

    emit triggered(p);
}




