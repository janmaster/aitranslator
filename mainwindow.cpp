#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QSpacerItem>

void cpyExists(QString s, QString d){
    QFile::remove(d);
    QFile::copy(s, d);
    QFile::setPermissions(d, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    m_exePath = QApplication::applicationFilePath();
    m_appPath = QDir::homePath() + "/.config/" + QApplication::organizationName() + "/" + QApplication::applicationName();
    m_confPath = m_appPath +  "/" + QApplication::applicationName() + ".conf";
    m_promptPath = m_appPath +  "/prompts";

    ACTION_MENU = tr("Меню действий");
    ACTION_SCREENSHOT = tr("Скриншот области экрана");

    QApplication::setStyle("fusion");
    setWindowFlags(Qt::Window
                   | Qt::WindowTitleHint
                   | Qt::WindowSystemMenuHint
                   | Qt::WindowCloseButtonHint);
    ui->setupUi(this);
    this->setWindowIcon(QIcon(":/png/notepad.png"));
    connect(ui->pushButton, &QPushButton::pressed, this, &MainWindow::close);
    connect(ui->pushButton_2 , &QPushButton::pressed, this, &MainWindow::addNewNetworkParam);

    setWindowTitle(QString(APPLICATION_NAME) + " - настройки");
    setTray();
    settings_load();

    ui->tableWidget->setColumnCount(2);
    ui->tableWidget->horizontalHeader()->setVisible(false);   // без шапки — читается как список
    ui->tableWidget->verticalHeader()->setVisible(false);
    ui->tableWidget->setShowGrid(true);                       // без сетки — не простыня
    ui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);

    QHeaderView* h = ui->tableWidget->horizontalHeader();
    h->setSectionResizeMode(0, QHeaderView::Stretch);   // имя — забирает всё свободное место
    h->setSectionResizeMode(1, QHeaderView::Fixed);     // кнопка — намертво
    ui->tableWidget->setColumnWidth(1, 24);

    for(llm::NetworkParam* np: llm_conn_param){
        viewNetworkParam(np, llm_conn_param.indexOf(np));
    }

    connect(ui->tableWidget, &QTableWidget::itemChanged, this, &MainWindow::connectionNameChanged);

    connect(ui->tableWidget, &QTableWidget::currentCellChanged, this,
            [this](int currentRow, int currentColumn, int previousRow, int previousColumn) {
                Q_UNUSED(currentColumn);
                Q_UNUSED(previousRow);
                Q_UNUSED(previousColumn);
                if (currentRow < 0)
                    return;
                ui->stackedWidget->setCurrentIndex(currentRow);
            });

    m_watcher = new PromptFolderWatcher(m_promptPath, this);

    connect(m_watcher, &PromptFolderWatcher::treeChanged,
            this, [](){
        qDebug()<<"watcher signal!";
    });

    connect(ui->treeWidget, &QTreeWidget::itemExpanded, this,
            [this](QTreeWidgetItem* item) {
                if (item->childCount() > 0) {
                    s->setValue("prompt_tree_state/" + item->text(0), true);
                }
            });
    connect(ui->treeWidget, &QTreeWidget::itemCollapsed, this,
            [this](QTreeWidgetItem* item) {
                if (item->childCount() > 0) {
                    s->setValue("prompt_tree_state/" + item->text(0), false);
                }
            });
    connect(ui->tabWidget, &QTabWidget::currentChanged, [this](int idx){
        if(idx == 2){
            refreshPromptTree();
        }
    });

    refreshPromptTree();
    loadActions();

    QTimer::singleShot(100, this, [this]() {
        adjustSize();
        setMinimumSize(size());
    });
}

void MainWindow::loadActions(){
    for(int i = 0; i < ACTIONS_COUNT; i++){
        wa[i] = new WidgetAction(m_promptPath, this);
        wa[i]->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
        int row = i / 2;
        int col = i % 2;

        ui->lt_wdgActions->addWidget(wa[i], row, col);

        wa[i]->setTitle(tr("Действие ") + QString::number(i - 1));
        connect(m_watcher, &PromptFolderWatcher::treeChanged, wa[i], &WidgetAction::updateTreeCombo);
    }

    ui->lt_wdgActions->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding), 3, 0);

    wa[0]->setTitle("Глобальное выделение");
    wa[0]->hideUi(wa[0]->keyEdit);
    wa[1]->setTitle("Скриншот области экрана");
    wa[1]->hideUi(wa[1]->cbActionList);



    if(!s->contains("action0/enabled")){
        s->setValue("action0/enabled", true);
        s->setValue("action0/mouse", 5);
        s->setValue("action0/key", 0);
        s->setValue("action0/action", ACTION_MENU);
    }
    if(!s->contains("action1/enabled")){
        s->setValue("action1/enabled", true);
        s->setValue("action1/mouse", 0);
        s->setValue("action1/key", "Alt+1");
        s->setValue("action1/action", ACTION_SCREENSHOT);
    }
    if(!s->contains("action2/enabled")){
        s->setValue("action2/enabled", false);
        s->setValue("action2/mouse", 0);
        s->setValue("action2/key", 0);
        s->setValue("action2/action", ACTION_MENU);
    }
    if(!s->contains("action3/enabled")){
        s->setValue("action3/enabled", false);
        s->setValue("action3/mouse", 0);
        s->setValue("action3/key", 0);
        s->setValue("action3/action", ACTION_MENU);
    }
    if(!s->contains("action4/enabled")){
        s->setValue("action4/enabled", false);
        s->setValue("action4/mouse", 0);
        s->setValue("action4/key", 0);
        s->setValue("action4/action", ACTION_MENU);
    }

    for(int i = 0; i < ACTIONS_COUNT; i++){
        wa[i]->setEnabled(s->value("action" + QString::number(i) + "/enabled").toBool());
        wa[i]->setMouse(s->value("action" + QString::number(i) + "/mouse").toInt());
        wa[i]->setKey(s->value("action" + QString::number(i) + "/key").toString());
        wa[i]->setAction(s->value("action" + QString::number(i) + "/action").toString());

        connect(wa[i], &WidgetAction::changed, this, [this, i](){
            s->setValue("action" + QString::number(i) + "/enabled", wa[i]->getEnabled());
            s->setValue("action" + QString::number(i) + "/mouse", wa[i]->getMouse());
            s->setValue("action" + QString::number(i) + "/key", wa[i]->getKey());
            s->setValue("action" + QString::number(i) + "/action", wa[i]->getAction());
        });
        connect(wa[i], &WidgetAction::changed, this, &MainWindow::updateMouseButtonCombobox);
    }
    updateMouseButtonCombobox();

    for(int i = 0; i < ACTIONS_COUNT; i++){
        wa[i]->setEnabled(s->value("action" + QString::number(i) + "/enabled").toBool());
        wa[i]->setMouse(s->value("action" + QString::number(i) + "/mouse").toInt());
        wa[i]->setKey(s->value("action" + QString::number(i) + "/key").toString());
        wa[i]->setAction(s->value("action" + QString::number(i) + "/action").toString());

        if(i == 0){
            a[i] = new ActionGlobSelection(wa[i], this);
        }
        else {
            a[i] = new Action(wa[i], this);
        }
        a[i]->start_Hook();
        connect(wa[i], &WidgetAction::changed, a[i], &Action::start_Hook);
        connect(a[i], &Action::send, this, &MainWindow::send);

        connect(wa[i], &WidgetAction::changed, this, [this, i](){
            s->setValue("action" + QString::number(i) + "/enabled", wa[i]->getEnabled());
            s->setValue("action" + QString::number(i) + "/mouse", wa[i]->getMouse());
            s->setValue("action" + QString::number(i) + "/key", wa[i]->getKey());
            s->setValue("action" + QString::number(i) + "/action", wa[i]->getAction());
        });
        connect(wa[i], &WidgetAction::changed, this, &MainWindow::updateMouseButtonCombobox);
    }
}

void MainWindow::updateMouseButtonCombobox(){
    int userOfButton4 = -1;
    int userOfButton5 = -1;

    for (int i = 0; i < ACTIONS_COUNT; i++) {
        if (wa[i]->getMouse() == 4) userOfButton4 = i;
        if (wa[i]->getMouse() == 5) userOfButton5 = i;
    }

    for (int i = 0; i < ACTIONS_COUNT; i++) {
        wa[i]->enableMouseKey(4, userOfButton4 == -1 || userOfButton4 == i);
        wa[i]->enableMouseKey(5, userOfButton5 == -1 || userOfButton5 == i);
    }
}




void MainWindow::viewNetworkParam(llm::NetworkParam* np, int idx){
    if(!np)
        return;
    int r = ui->tableWidget->rowCount();
    ui->tableWidget->insertRow(r);
    ui->tableWidget->blockSignals(true);

    QTableWidgetItem* item = new QTableWidgetItem(np->name);

    ui->tableWidget->setItem(r, 0, item);

    WidgetNetworkParam* wdgNetworkParam = new WidgetNetworkParam(np);
    ui->stackedWidget->addWidget(wdgNetworkParam);
    ui->stackedWidget->setCurrentWidget(wdgNetworkParam);
    connect(wdgNetworkParam, &WidgetNetworkParam::changed, this, [this, wdgNetworkParam](){
        llm_conn[llm_conn_param.indexOf(wdgNetworkParam->networkParam)]->Reconnect();
        saveNetworkParams();
    });

    if(!idx)
        return;
    QPushButton* btn = new QPushButton;
    btn->setIcon(QIcon::fromTheme("edit-delete"));
    btn->setFixedSize(QSize(24, 24));
    btn->setIconSize(QSize(12, 12));
    btn->setToolTip( tr("Удалить соединение") );

    auto* cell = new QWidget;
    auto* lay = new QHBoxLayout(cell);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->addWidget(btn, 0, Qt::AlignCenter);
    ui->tableWidget->setCellWidget(r, 1, cell);
    connect(btn, &QPushButton::clicked, this, [this, np](){
        delNetworkParam(np);
    });

    ui->tableWidget->blockSignals(false);
}

void MainWindow::delNetworkParam(int idx){
    if(idx < 1 || idx >= llm_conn_param.count()) return;
    llm::NetworkParam* np = llm_conn_param.takeAt(idx);
    llm::LlmConnector* conn = llm_conn.takeAt(idx);
    ui->tableWidget->removeRow(idx);
    delete ui->stackedWidget->widget(idx);
    delete conn;
    delete np;
    ui->tableWidget->setCurrentCell(0, 0);
}

void MainWindow::delNetworkParam(llm::NetworkParam* np){
    if(np){
        int idx = llm_conn_param.indexOf(np);
        if(idx >= 1)
            delNetworkParam(idx);
    }
}

MainWindow::~MainWindow()
{
    while(!llm_conn_param.isEmpty())
        delete llm_conn_param.takeLast();
    while(!llm_conn.isEmpty())
        delete llm_conn.takeLast();
    delete ui;
}

void MainWindow::closeEvent(QCloseEvent *event){
    settings_save();
    event->accept();
}

void MainWindow::settings_load(){

    if(!QFile::exists(m_confPath)){
        QDir dir(QFileInfo(m_confPath).absolutePath());
        if (!dir.exists()) {
            dir.mkpath(".");
        }
    }

    if (!QDir(m_promptPath).exists())
        createDefaultPromptPath();

    s = new QSettings(m_confPath, QSettings::IniFormat, this);

    m_screenshotPath = s->value("locations/scr_path", QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) + "/AiTranslator").toString();
    if(!QFile::exists(m_screenshotPath)){
        QDir dir(m_screenshotPath);
        if (!dir.exists()) {
            dir.mkpath(".");
        }
    }

    loadNetworkParams();

    ui->splitter->restoreState(s->value("window/splitter0").toByteArray());
}

void MainWindow::connectionNameChanged(QTableWidgetItem* item){
    if (item->column() != 0) return;
    int row = item->row();
    QString oldName = llm_conn_param[row]->name;
    QString newName = item->text();

    if (oldName == newName) return;

    for (int i = 0; i < llm_conn_param.size(); ++i) {
        if (i == row) continue;
        if (llm_conn_param[i]->name == newName) {

            ui->tableWidget->blockSignals(true);
            item->setText(oldName);
            ui->tableWidget->blockSignals(false);

            QMessageBox::warning(this, tr("Дубликат имени"),
                                 tr("Соединение с именем \"") + newName + tr("\" уже существует."));
            return;
        }
    }

    llm_conn_param[row]->name = newName;

    s->beginGroup("prompts");
    const QStringList keys = s->childKeys();
    for (const QString& key : keys) {
        if (s->value(key).toString() == oldName) {
            s->setValue(key, newName);
        }
    }
    const QStringList groups = s->childGroups();
    for (const QString& group : groups) {
        s->beginGroup(group);
        const QStringList subKeys = s->childKeys();
        for (const QString& key : subKeys) {
            if (s->value(key).toString() == oldName) {
                s->setValue(key, newName);
            }
        }
        s->endGroup();
    }
    s->endGroup();
}


void MainWindow::onWindowClose(){

}




void MainWindow::settings_save(){
    s->setValue("window/splitter0", ui->splitter->saveState());
    saveNetworkParams();
}

void MainWindow::createDefaultPromptPath(){
    QDir(m_promptPath).mkpath(".");
    QString fname;

    fname = tr("Перевести на En.txt");
    cpyExists(":/prompts/Translate to En.txt", m_promptPath + QDir::separator() + fname);

    fname = tr("Перевести на Fr.txt");
    cpyExists(":/prompts/Translate to Fr.txt", m_promptPath + QDir::separator() + fname);

    fname = tr("Перевести на De.txt");
    cpyExists(":/prompts/Translate to De.txt", m_promptPath + QDir::separator() + fname);

    fname = tr("_Перевести на Ru.txt");
    cpyExists(":/prompts/Translate to Ru.txt", m_promptPath + QDir::separator() + fname);

    fname = tr("Одновременный перевод на En, Fr, De, Ru.txt");
    cpyExists(":/prompts/Translate to En, Fr, De, Ru.txt", m_promptPath + QDir::separator() + fname);

    QString p = m_promptPath + QDir::separator() + tr("Дополнительно");
    QDir(p).mkpath(".");

    fname = tr("Распознать изображение.txt");
    cpyExists(":/prompts/OCR.txt", p + QDir::separator() + fname);

    fname = tr("Сказать что на изображении.txt");
    cpyExists(":/prompts/Describe image.txt", p + QDir::separator() + fname);

    fname = tr("Ответить на вопрос.txt");
    cpyExists(":/prompts/Answer.txt", p + QDir::separator() + fname);

}





void MainWindow::setTray(){
    tray = new QSystemTrayIcon(this);

    trayMenu = new QMenu(this);
    QAction* act_exit = new QAction("Выход", this);
    connect(act_exit, &QAction::triggered, this, &MainWindow::exit );
    QAction* act_about = new QAction("О программе", this);
    connect(act_about, &QAction::triggered, this, &MainWindow::menu_about);
    QAction* act_options = new QAction("Настройки", this);
    connect(act_options, &QAction::triggered, this, &MainWindow::menu_options);
    connect(tray, &QSystemTrayIcon::activated,
            this, [&](QSystemTrayIcon::ActivationReason reason){
                if (reason == QSystemTrayIcon::DoubleClick)
                    menu_options();
            });
    trayMenu->addAction(act_options);
    trayMenu->addAction(act_about);
    trayMenu->addSeparator();
    trayMenu->addAction(act_exit);
    tray->setContextMenu(trayMenu);

    tray->setIcon(QIcon(":/png/notepad.png"));
    tray->show();
}

void MainWindow::menu_about(){
    QMessageBox::about(this, tr("AI Translator"), "<table width=100% border=0 cellpadding=5><tr>"
        "<td><b>" +  QString(APPLICATION_NAME) + tr("</b> - LLM переводчик. <br><br>Версия: ") + QString(APPLICATION_VERSION) + "<br><br>"
        + tr("Все права защищены. © 2025 Сухарев Иван. <br><br>")
        + tr("Использована среда Qt<br>")
        + tr("Выпущено под лицензией LGPLv3</td></tr></table>"));
}

void MainWindow::menu_options(){
    this->show();
}

void MainWindow::exit(){

    QApplication::quit();
}

void MainWindow::loadNetworkParams(){
    QStringList net_list = s->value("network", QStringList()).toStringList();
    if(net_list.isEmpty()){
        llm::NetworkParam np;
        np.toRowSaveList(&net_list);
        s->setValue("network", net_list);
    }
    net_list = s->value("network", QStringList()).toStringList();
    llm::NetworkParam* np;
    while(!net_list.isEmpty()){
        np = new llm::NetworkParam;
        np->fromRowSaveList(&net_list);
        llm_conn_param << np;
        addConnector(np);
    }
}

void MainWindow::addConnector(llm::NetworkParam* np){
    llm::LlmConnector* conn = new llm::LlmConnector(np, this);
    connect(conn, &llm::LlmConnector::connected, this, &MainWindow::connector_connected);
    connect(conn, &llm::LlmConnector::disconnected, this, &MainWindow::connector_disconnected);
    connect(conn, &llm::LlmConnector::responseReceived, this, &MainWindow::connector_responseReceived);
    connect(conn, &llm::LlmConnector::errorOccurred, this, &MainWindow::connector_errorOccurred);
    conn->Connect();
    llm_conn << conn;
}

void MainWindow::saveNetworkParams(){
    QStringList net_list;
    for(llm::NetworkParam* np: llm_conn_param){
        if(np)
            np->toRowSaveList(&net_list);
    }
    s->setValue("network", net_list);
}

void MainWindow::addNewNetworkParam(){
    llm::NetworkParam* np = new llm::NetworkParam;
    int cn = 1;
    QString new_name = tr("Новое соединение ");
    for(llm::NetworkParam* param:  llm_conn_param){
        if(param->name == new_name + QString::number(cn))
            cn++;
    }
    np->name = new_name + QString::number(cn);
    llm_conn_param << np;
    viewNetworkParam(np, llm_conn_param.count() - 1);
    addConnector(np);
}



void MainWindow::connector_connected(){
    qDebug() << "Connected";
}

void MainWindow::connector_disconnected(){
    qDebug() << "disconnected";
}

void MainWindow::connector_responseReceived(const llm::Response& resp){
    FloatingWindow* fw = new FloatingWindow(this);
    fw->setZoomFactor(s->value("FloatingWindow/zoom_factor", 0).toInt());
    fw->setWindowSize(s->value("FloatingWindow/width", 200).toInt(), s->value("FloatingWindow/height", 300).toInt());
    connect(fw, &FloatingWindow::zoomChanged, this, [this](int z) { s->setValue("FloatingWindow/zoom_factor", z); } );
    connect(fw, &FloatingWindow::resized, this, [this](int x, int y) {
        s->setValue("FloatingWindow/width", x);
        s->setValue("FloatingWindow/height", y);
    } );

    fw->setTitle(tr("Перевод ") + QString::number(double(resp.time) / 1000, 'f', 2 ) + "c.");
    fw->setMessage(resp.response);
    fw->showAt();
}

void MainWindow::connector_errorOccurred(const QString& errText){
    qDebug() << errText;
}

void MainWindow::refreshPromptTree()
{
    QHash<QString, bool> expandState;
    QString selectedItem;

    QTreeWidgetItemIterator it(ui->treeWidget);
    while (*it) {
        QTreeWidgetItem* item = *it;

        if (item->childCount() > 0) {
            // Это папка
            expandState[item->text(0)] = item->isExpanded();
        } else if (item->isSelected()) {
            if (item->parent()) {
                selectedItem = item->parent()->text(0) + "/" + item->text(0);
            } else {
                selectedItem = item->text(0);
            }
        }
        ++it;
    }

    ui->treeWidget->setUpdatesEnabled(false);

    ui->treeWidget->clear();

    QDir root(m_promptPath);
    if (!root.exists()) {
        root.mkpath(".");
        ui->treeWidget->setUpdatesEnabled(true);
        return;
    }

    QTreeWidgetItem* itemToSelect = nullptr;
    const QStringList rootFiles = root.entryList(QStringList() << "*.txt" << "*.md",
                                                 QDir::Files, QDir::Name);
    for (const QString& file : rootFiles) {
        QTreeWidgetItem* fileItem = new QTreeWidgetItem(ui->treeWidget);
        fileItem->setText(0, file);
        fileItem->setFlags(fileItem->flags() | Qt::ItemIsSelectable);

        QComboBox* combo = new QComboBox();
        for (llm::NetworkParam* np : llm_conn_param) {
            combo->addItem(np->name);
        }

        const QString relativePath = file;   // без папки
        const QString savedConn = s->value("prompts/" + relativePath).toString();
        int idx = combo->findText(savedConn);
        combo->setCurrentIndex(idx >= 0 ? idx : 0);

        connect(combo, &QComboBox::currentTextChanged, this,
                [this, relativePath](const QString& text) {
                    s->setValue("prompts/" + relativePath, text);
                });

        ui->treeWidget->setItemWidget(fileItem, 1, combo);

        if (relativePath == selectedItem) {
            itemToSelect = fileItem;
        }
    }


    const QStringList folders = root.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);

    for (const QString& folder : folders) {
        QTreeWidgetItem* folderItem = new QTreeWidgetItem(ui->treeWidget);
        folderItem->setText(0, folder);
        folderItem->setFlags(folderItem->flags() & ~Qt::ItemIsSelectable);

        QDir subDir(root.filePath(folder));
        const QStringList files = subDir.entryList(QStringList() << "*.txt" << "*.md",
                                                   QDir::Files, QDir::Name);



        for (const QString& file : files) {
            QTreeWidgetItem* fileItem = new QTreeWidgetItem(folderItem);
            fileItem->setText(0, file);
            fileItem->setFlags(fileItem->flags() | Qt::ItemIsSelectable);

            QComboBox* combo = new QComboBox();
            for (llm::NetworkParam* np : llm_conn_param) {
                combo->addItem(np->name);
            }

            const QString relativePath = folder + "/" + file;
            const QString savedConn = s->value("prompts/" + relativePath).toString();
            int idx = combo->findText(savedConn);
            combo->setCurrentIndex(idx >= 0 ? idx : 0);

            connect(combo, &QComboBox::currentTextChanged, this,
                    [this, relativePath](const QString& text) {
                        s->setValue("prompts/" + relativePath, text);
                    });

            ui->treeWidget->setItemWidget(fileItem, 1, combo);

            if (relativePath == selectedItem) {
                itemToSelect = fileItem;
            }
        }

        if (expandState.contains(folder)) {
            folderItem->setExpanded(expandState[folder]);
        } else {
            // Если папки не было раньше — прочитать из настроек
            bool wasExpanded = s->value("prompt_tree_state/" + folder, true).toBool();
            folderItem->setExpanded(wasExpanded);
        }


    }

    if (itemToSelect) {
        ui->treeWidget->setCurrentItem(itemToSelect);
    }

    ui->treeWidget->resizeColumnToContents(0);

    ui->treeWidget->setUpdatesEnabled(true);
}


void MainWindow::send(QString prompt, QString fileName){
    llm::LlmConnector* c = getConnectorByFilename(fileName);
    if(!c){
        emit connector_errorOccurred("Unknown connector for: " + fileName);
        return;
    }
    c->send(prompt);
}




llm::LlmConnector* MainWindow::getConnectorByFilename(const QString& fileName){
    if (fileName.isEmpty())
        return nullptr;
    QString relativePath = fileName;
    if (QFileInfo(fileName).isAbsolute()) {
        relativePath = QDir(m_promptPath).relativeFilePath(fileName);
    }
    QString connName = s->value("prompts/" + relativePath).toString();
    if (!connName.isEmpty()) {
        for (int i = 0; i < llm_conn_param.size(); ++i) {
            if (llm_conn_param[i]->name == connName) {
                qDebug() << "Prompt file:" << relativePath
                         << "| Connection name:" << connName
                         << "| Using connection index:" << i;
                return llm_conn[i];
            }
        }
        return llm_conn[0];
    }
    return nullptr;
}










void MainWindow::on_pushButton_3_clicked()
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_promptPath));
}

