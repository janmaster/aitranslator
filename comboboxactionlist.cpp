// ComboBoxActionList.cpp
#include "ComboBoxActionList.h"
#include <QDir>
#include <QFileInfo>
#include <QDirIterator>
#include <QDebug>

ComboBoxActionList::ComboBoxActionList(const QString& promptsFolder, QWidget* parent)
    : QComboBox(parent)
    , m_promptsFolder(promptsFolder)
    , m_lastValidIndex(-1)
{
    m_model = new QStandardItemModel(this);
    setModel(m_model);

    updateTree();
    connect(this, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ComboBoxActionList::onCurrentIndexChanged);
}

void ComboBoxActionList::updateTree()
{
    // Сохраняем текущий выбор
    QString currentText = currentAction();

    // Очищаем модель
    m_model->clear();
    m_lastValidIndex = -1;

    // Добавляем фиксированные действия
    setupFixedActions();

    // Загружаем промпты из папки
    loadPromptsFromFolder();

    // Восстанавливаем предыдущий выбор
    if (!currentText.isEmpty()) {
        setCurrentAction(currentText);
    }


}

void ComboBoxActionList::setupFixedActions()
{
    // Глобальное выделение
    QStandardItem* globalItem = new QStandardItem(ACTION_MENU);
    globalItem->setData("global_capture", Qt::UserRole);
    m_model->appendRow(globalItem);

    // Скриншот области экрана
    QStandardItem* screenshotItem = new QStandardItem(ACTION_SCREENSHOT);
    screenshotItem->setData("screenshot_area", Qt::UserRole);
    m_model->appendRow(screenshotItem);

    // Разделитель (необязательно, но визуально приятно)
    QStandardItem* separator = new QStandardItem();
    separator->setFlags(Qt::NoItemFlags);
    m_model->appendRow(separator);
}

void ComboBoxActionList::loadPromptsFromFolder()
{
    qDebug()<<"папка промптов"<<m_promptsFolder;
    QDir dir(m_promptsFolder);
    if (!dir.exists()) return;


    // Файлы из корня - UserRole пустой
    QStringList files = dir.entryList(QDir::Files, QDir::Name);
    for (const QString& fileName : files) {
        QFileInfo fi(fileName);
        QStandardItem* item = new QStandardItem(fi.baseName());
        item->setData("", Qt::UserRole);   // пустой = корень
        m_model->appendRow(item);
    }

    // Папки с файлами
    QStringList folders = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString& folderName : folders) {
        addGroupHeader(folderName);

        QDir subDir(dir.filePath(folderName));
        QStringList subFiles = subDir.entryList(QDir::Files, QDir::Name);
        for (const QString& fileName : subFiles) {
            QFileInfo fi(fileName);
            QStandardItem* item = new QStandardItem(QString("    %1").arg(fi.baseName()));
            item->setData(folderName, Qt::UserRole);   // имя папки
            m_model->appendRow(item);
        }
    }
}

void ComboBoxActionList::addGroupHeader(const QString& name)
{
    QStandardItem* header = new QStandardItem(name);
    header->setFlags(Qt::ItemIsEnabled);   // видим, но не выбираем
    header->setSelectable(false);
    header->setForeground(Qt::gray);
    m_model->appendRow(header);
}

void ComboBoxActionList::addPromptItem(const QString& displayText, const QString& filePath)
{
    QStandardItem* item = new QStandardItem(displayText);
    item->setData(filePath, Qt::UserRole);   // храним путь к файлу
    m_model->appendRow(item);
}

QString ComboBoxActionList::currentAction() const
{
    int index = currentIndex();
    if (index < 0 || index >= m_model->rowCount())
        return QString();

    QStandardItem* item = m_model->item(index);
    return item ? item->text().trimmed() : QString();
}

bool ComboBoxActionList::setCurrentAction(const QString& actionText)
{
    for (int i = 0; i < m_model->rowCount(); ++i) {
        QStandardItem* item = m_model->item(i);
        if (!item || !item->isSelectable()) continue;

        // Вычисляем actionData для этого элемента
        QString itemActionData;
        if (i == 0) {
            itemActionData = ACTION_MENU;
        } else if (i == 1) {
            itemActionData = ACTION_SCREENSHOT;
        } else {
            QString baseName = item->text().trimmed();
            QString folder = item->data(Qt::UserRole).toString();

            if (folder.isEmpty()) {
                itemActionData = baseName + ".txt";
            } else {
                itemActionData = folder + "/" + baseName + ".txt";
            }
        }

        if (itemActionData == actionText) {
            blockSignals(true);
            setCurrentIndex(i);
            blockSignals(false);
            return true;
        }
    }
    return false;
}

void ComboBoxActionList::onCurrentIndexChanged(int index)
{
    if (index >= 0 && index < m_model->rowCount()) {
        QStandardItem* item = m_model->item(index);
        if (item && !item->isSelectable()) {
            if (m_lastValidIndex >= 0) {
                blockSignals(true);
                setCurrentIndex(m_lastValidIndex);
                blockSignals(false);
                return;
            }
        }
    }

    m_lastValidIndex = index;

    QString actionData = currentActionData();

    if (index == 0) {
        actionData = ACTION_MENU;
    } else if (index == 1) {
        actionData = ACTION_SCREENSHOT;
    } else {
        QStandardItem* item = m_model->item(index);
        QString baseName = item->text().trimmed();
        QString folder = item->data(Qt::UserRole).toString();

        if (folder.isEmpty()) {
            actionData = baseName + ".txt";
        } else {
            actionData = folder + "/" + baseName + ".txt";
        }
    }

    if (!actionData.isEmpty() && actionData != m_previousAction) {
        m_previousAction = actionData;
        qDebug()<<actionData;
        emit actionChanged(actionData);
    }
}

QString ComboBoxActionList::currentActionData(){
    QString actionData;
    int idx = currentIndex();
    if (idx == 0) {
        actionData = ACTION_MENU;
    } else if (idx == 1) {
        actionData = ACTION_SCREENSHOT;
    } else {
        QStandardItem* item = m_model->item(idx);
        QString baseName = item->text().trimmed();
        QString folder = item->data(Qt::UserRole).toString();

        if (folder.isEmpty()) {
            actionData = baseName + ".txt";
        } else {
            actionData = folder + "/" + baseName + ".txt";
        }
    }
    if(actionData.isEmpty()){
        setCurrentIndex(0);
        actionData = ACTION_MENU;
        emit actionChanged(actionData);
    }
    return actionData;
}








