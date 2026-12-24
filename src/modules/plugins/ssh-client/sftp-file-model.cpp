#include "sftp-file-model.h"
#include <QDebug>

/**
 * @brief Constructs a QAbstractListModel interface for SFTP directory exploration.
 * @param parent Optional parent QObject.
 */
SftpFileModel::SftpFileModel(QObject* parent)
    : QAbstractListModel(parent)
    , m_client(nullptr)
    , m_loading(false)
{
}

SftpFileModel::~SftpFileModel() = default;

SftpClient *SftpFileModel::client() const
{
    return m_client;
}

/**
 * @brief Binds the abstract list model to a concrete SFTP client instance.
 * @param client Pointer to the active SftpClient handling remote I/O.
 */
void SftpFileModel::setClient(SftpClient* client)
{
    if (m_client == client) {
        return;
    }

    if (m_client) {
        disconnect(m_client, nullptr, this, nullptr);
    }

    m_client = client;

    if (m_client) {
        connect(m_client, &SftpClient::directoryListed, this, &SftpFileModel::handleDirectoryListed);
        connect(m_client, &SftpClient::errorOccurred, this, &SftpFileModel::handleSftpError);
        connect(m_client, &SftpClient::readyChanged, this, [this]() {
            // Navigate to home when client becomes ready
            if (m_client && m_client->ready() && m_currentPath.isEmpty()) {
                navigateTo(".");
            }
        });
        
        // If client is already ready, navigate now
        if (m_client->ready()) {
            navigateTo(".");
        }
    }
    else {
        clear();
    }

    emit clientChanged();
}

QString SftpFileModel::currentPath() const
{
    return m_currentPath;
}

bool SftpFileModel::loading() const
{
    return m_loading;
}

void SftpFileModel::clear()
{
    beginResetModel();
    m_entries.clear();
    m_currentPath.clear();
    endResetModel();

    emit currentPathChanged();
}

void SftpFileModel::setLoading(bool loading)
{
    if (m_loading != loading) {
        m_loading = loading;
        emit loadingChanged();
    }
}

/**
 * @brief Triggers a directory listing for a specific remote path.
 * @param path The absolute or relative target directory.
 */
void SftpFileModel::navigateTo(const QString& path)
{
    if (!m_client) {
        return;
    }
    
    setLoading(true);
    m_client->listDirectory(path);
}

/**
 * @brief Shifts the current directory focus upwards to the parent node.
 */
void SftpFileModel::navigateUp()
{
    if (m_currentPath.isEmpty() || m_currentPath == "/") {
        return;
    }
    
    // Get parent path
    QString parentPath = m_currentPath;
    if (parentPath.endsWith('/')) {
        parentPath.chop(1);
    }

    int lastSlash = parentPath.lastIndexOf('/');
    if (lastSlash >= 0) {
        parentPath = parentPath.left(lastSlash);
        if (parentPath.isEmpty()) {
            parentPath = "/";
        }
    }
    else {
        parentPath = "/";
    }
    
    navigateTo(parentPath);
}

/**
 * @brief Re-evaluates the currently locked explicit or implicit path constraints.
 */
void SftpFileModel::refresh()
{
    if (!m_currentPath.isEmpty()) {
        navigateTo(m_currentPath);
    }
}

int SftpFileModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }

    return m_entries.count();
}

QVariant SftpFileModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.count()) {
        return QVariant();
    }

    const SftpEntry& entry = m_entries.at(index.row());

    switch (role) {
    case NameRole: return entry.name;
    case PathRole: return entry.path;
    case IsDirRole: return entry.isDir;
    case SizeRole: return entry.size;
    case ModifiedRole: return entry.lastModified;
    case Qt::DisplayRole: return entry.name;
    }

    return QVariant();
}

QHash<int, QByteArray> SftpFileModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[NameRole] = "name";
    roles[PathRole] = "path";
    roles[IsDirRole] = "isDir";
    roles[SizeRole] = "size";
    roles[ModifiedRole] = "modified";
    return roles;
}

/**
 * @brief Private slot mapping the asynchronous SFTP layout struct into UI models.
 * @param path Evaluated layout directory.
 * @param files Ordered file metrics container.
 */
void SftpFileModel::handleDirectoryListed(const QString& path, const QVariantList& files)
{
    setLoading(false);
    
    beginResetModel();
    m_entries.clear();
    
    // Normalize current path
    m_currentPath = path;
    if (!m_currentPath.endsWith('/') && m_currentPath != "/") {
        // Keep as-is for display
    }
    
    // Add ".." entry if not at root
    if (m_currentPath != "/") {
        SftpEntry upEntry;
        upEntry.name = "..";
        upEntry.path = ""; // Special marker for parent
        upEntry.isDir = true;
        m_entries.append(upEntry);
    }

    // Build entries list
    QList<SftpEntry> dirs;
    QList<SftpEntry> filesOnly;
    
    for (const QVariant& v : files) {
        QVariantMap info = v.toMap();
        QString name = info["name"].toString();
        if (name == "." || name == "..") {
            continue;
        }

        SftpEntry entry;
        entry.name = name;
        
        QString fullPath = m_currentPath;
        if (!fullPath.endsWith("/")) {
            fullPath += "/";
        }

        fullPath += name;
        entry.path = fullPath;
        
        entry.isDir = info["isDir"].toBool();
        entry.size = info["size"].toLongLong();
        entry.lastModified = info["lastModified"].toDateTime();
        
        if (entry.isDir) {
            dirs.append(entry);
        }
        else {
            filesOnly.append(entry);
        }
    }
    
    // Sort directories first, then files (alphabetically)
    std::sort(dirs.begin(), dirs.end(), [](const SftpEntry& a, const SftpEntry& b) {
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });

    std::sort(filesOnly.begin(), filesOnly.end(), [](const SftpEntry& a, const SftpEntry& b) {
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });
    
    m_entries.append(dirs);
    m_entries.append(filesOnly);
    
    endResetModel();
    emit currentPathChanged();
}

void SftpFileModel::handleSftpError(const QString& message)
{
    setLoading(false);
    qWarning() << "SFTP Model Error:" << message;
}
