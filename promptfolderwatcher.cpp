#include "promptfolderwatcher.h"

PromptFolderWatcher::PromptFolderWatcher(const QString& watchPath, QObject* parent)
    : QObject(parent), m_watchPath(watchPath)
{
    m_watcher = new QFileSystemWatcher(this);
    connect(m_watcher, &QFileSystemWatcher::directoryChanged,
            this, &PromptFolderWatcher::onDirectoryChanged);

    m_debounceTimer = new QTimer(this);
    m_debounceTimer->setSingleShot(true);
    m_debounceTimer->setInterval(200);
    connect(m_debounceTimer, &QTimer::timeout,
            this, &PromptFolderWatcher::emitTreeChanged);

    syncWatchedPaths();
}

QString PromptFolderWatcher::watchPath() const
{
    return m_watchPath;
}

void PromptFolderWatcher::syncWatchedPaths()
{
    // Убираем все пути, которые смотрели до этого
    const QStringList dirs = m_watcher->directories();
    if(!dirs.isEmpty()){
        m_watcher->removePaths(dirs);
    }

    // Если корневой папки нет — создаём, чтобы было за чем следить
    QDir root(m_watchPath);
    if(!root.exists()){
        root.mkpath(".");
    }

    // Корневая папка: ловим создание/удаление подпапок
    m_watcher->addPath(m_watchPath);

    // Подпапки: ловим создание/удаление файлов внутри них
    const QStringList folders = root.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for(const QString& folder : folders){
        m_watcher->addPath(root.filePath(folder));
    }
}

void PromptFolderWatcher::onDirectoryChanged(const QString& path)
{
    Q_UNUSED(path);
    // Папки могли добавиться/удалиться — пересинхронизируем список наблюдения
    syncWatchedPaths();
    // Схлопываем серию изменений в один сигнал через debounce
    m_debounceTimer->start();
}

void PromptFolderWatcher::emitTreeChanged()
{
    emit treeChanged();
}