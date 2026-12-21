#ifndef PROMPTFOLDERWATCHER_H
#define PROMPTFOLDERWATCHER_H

#include <QObject>

#include <QObject>
#include <QFileSystemWatcher>
#include <QTimer>
#include <QDir>

class PromptFolderWatcher : public QObject
{
    Q_OBJECT
public:
    explicit PromptFolderWatcher(const QString& watchPath, QObject* parent = nullptr);
    QString watchPath() const;

signals:
    void treeChanged();   // пора перестраивать дерево

private slots:
    void onDirectoryChanged(const QString& path);
    void emitTreeChanged();

private:
    void syncWatchedPaths();

    QString m_watchPath;
    QFileSystemWatcher* m_watcher;
    QTimer* m_debounceTimer;
};

#endif // PROMPTFOLDERWATCHER_H
