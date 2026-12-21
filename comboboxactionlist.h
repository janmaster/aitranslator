#ifndef COMBOBOXACTIONLIST_H
#define COMBOBOXACTIONLIST_H

#include <QComboBox>
#include <QObject>
#include <QWidget>
#include <QStandardItemModel>
#include <QString>

#include "globals.h"

class ComboBoxActionList : public QComboBox {
    Q_OBJECT

public:
    explicit ComboBoxActionList(const QString& promptsFolder, QWidget* parent = nullptr);

    // Возвращает текущий выбранный текст действия
    QString currentAction() const;

    // Устанавливает выбранное действие по тексту
    bool setCurrentAction(const QString& actionText);

public slots:
    // Обновляет список промптов из папки, сохраняя текущий выбор
    void updateTree();

signals:
    // Сигнал при изменении действия, передаёт текст
    void actionChanged(const QString& actionText);

private:
    void setupFixedActions();
    void loadPromptsFromFolder();
    void addGroupHeader(const QString& name);
    void addPromptItem(const QString& displayText, const QString& filePath);

private slots:
    void onCurrentIndexChanged(int index);

private:
    QStandardItemModel* m_model;
    QString m_promptsFolder;
    int m_lastValidIndex;
    QString m_previousAction;

public:
    QString currentActionData();
};



#endif // COMBOBOXACTIONLIST_H
