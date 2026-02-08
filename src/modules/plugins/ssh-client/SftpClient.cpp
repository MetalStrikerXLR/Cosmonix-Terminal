#include "SftpClient.h"
#include <QtConcurrent>
#include <QFileInfo>
#include <QDebug>
#include <fcntl.h>
#include <QDesktopServices>
#include <QUrl>
#include <QDir>
#include <QUuid>

SftpClient::SftpClient(QMutex* sshMutex, QObject* parent)
    : QObject(parent)
    , m_ssh(nullptr)
    , m_sftp(nullptr)
    , m_sshMutex(sshMutex)
{
    m_watcher = new QFileSystemWatcher(this);
    connect(m_watcher, &QFileSystemWatcher::fileChanged, [this](const QString& path) {
        if (m_tempToRemote.contains(path)) {
            QString remotePath = m_tempToRemote.value(path);
            this->uploadFile(path, remotePath);
        }
    });
}

SftpClient::~SftpClient()
{
    if (m_sftp) {
        QMutexLocker locker(m_sshMutex);
        sftp_free(m_sftp);
        m_sftp = nullptr;
    }
}

void SftpClient::setSshSession(ssh_session ssh)
{
    QMutexLocker locker(m_sshMutex);
    if (m_sftp) {
        sftp_free(m_sftp);
        m_sftp = nullptr;
    }
    m_ssh = ssh;
    locker.unlock();
    emit readyChanged();
}

bool SftpClient::initSftp()
{
    if (m_sftp) return true;

    QMutexLocker locker(m_sshMutex);
    m_sftp = sftp_new(m_ssh);
    if (!m_sftp) {
        emit errorOccurred("Failed to create SFTP session");
        return false;
    }

    int rc = sftp_init(m_sftp);
    if (rc != SSH_OK) {
        emit errorOccurred("Failed to initialize SFTP subsystem: " + QString::number(rc));
        sftp_free(m_sftp);
        m_sftp = nullptr;
        return false;
    }

    return true;
}

void SftpClient::listDirectory(const QString& path)
{
    QtConcurrent::run([this, path]() {
        this->runListDir(path);
    });
}

QString SftpClient::getHomeDirectory()
{
    if (!initSftp()) return "/";
    
    QMutexLocker locker(m_sshMutex);
    char* homePath = sftp_canonicalize_path(m_sftp, ".");
    if (homePath) {
        QString result = QString::fromUtf8(homePath);
        ssh_string_free_char(homePath);
        return result;
    }
    return "/";
}

void SftpClient::runListDir(const QString& path)
{
    if (!initSftp()) return;

    emit operationStarted("Listing directory: " + path);

    QMutexLocker locker(m_sshMutex);
    
    // Canonicalize path to get absolute path (handles "." for home dir)
    QString resolvedPath = path;
    if (path == "." || path.isEmpty()) {
        char* canonical = sftp_canonicalize_path(m_sftp, ".");
        if (canonical) {
            resolvedPath = QString::fromUtf8(canonical);
            ssh_string_free_char(canonical);
        } else {
            resolvedPath = "/";
        }
    }
    
    sftp_dir dir = sftp_opendir(m_sftp, resolvedPath.toUtf8().constData());
    if (!dir) {
        emit errorOccurred("Could not open directory: " + resolvedPath);
        return;
    }

    QVariantList files;
    sftp_attributes attr;

    while ((attr = sftp_readdir(m_sftp, dir)) != nullptr) {
        QVariantMap fileInfo;
        fileInfo["name"] = QString::fromUtf8(attr->name);
        fileInfo["isDir"] = (attr->type == SSH_FILEXFER_TYPE_DIRECTORY);
        fileInfo["size"] = (qint64)attr->size;
        fileInfo["permissions"] = (int)attr->permissions;
        fileInfo["owner"] = QString::fromUtf8(attr->owner);
        fileInfo["group"] = QString::fromUtf8(attr->group);
        fileInfo["lastModified"] = QDateTime::fromSecsSinceEpoch(attr->mtime);
        
        files.append(fileInfo);
        sftp_attributes_free(attr);
    }

    sftp_closedir(dir);
    emit directoryListed(resolvedPath, files);
    emit operationFinished("Listing directory: " + resolvedPath, true);
}

void SftpClient::downloadFile(const QString& remotePath, const QString& localPath)
{
    QtConcurrent::run([this, remotePath, localPath]() {
        this->runDownload(remotePath, localPath);
    });
}

void SftpClient::downloadDirectory(const QString& remotePath, const QString& localPath)
{
    QtConcurrent::run([this, remotePath, localPath]() {
        this->runDownloadRecursive(remotePath, localPath);
    });
}

void SftpClient::runDownload(const QString& remotePath, const QString& localPath)
{
    if (!initSftp()) return;

    emit operationStarted("Downloading: " + remotePath);

    QMutexLocker locker(m_sshMutex);
    sftp_file file = sftp_open(m_sftp, remotePath.toUtf8().constData(), O_RDONLY, 0);
    if (!file) {
        emit errorOccurred("Failed to open remote file: " + remotePath);
        return;
    }

    sftp_attributes attr = sftp_fstat(file);
    qint64 totalSize = attr ? attr->size : 0;
    sftp_attributes_free(attr);

    QFile localFile(localPath);
    if (!localFile.open(QIODevice::WriteOnly)) {
        sftp_close(file);
        emit errorOccurred("Failed to open local file for writing: " + localPath);
        return;
    }

    char buffer[16384];
    qint64 bytesTotal = 0;
    int nbytes;

    while ((nbytes = sftp_read(file, buffer, sizeof(buffer))) > 0) {
        localFile.write(buffer, nbytes);
        bytesTotal += nbytes;
        emit operationProgress("Downloading: " + remotePath, bytesTotal, totalSize);
    }

    localFile.close();
    sftp_close(file);

    if (nbytes < 0) {
        emit errorOccurred("Error during SFTP read");
        emit operationFinished("Downloading: " + remotePath, false);
    } else {
        emit operationFinished("Downloading: " + remotePath, true);
    }
}
void SftpClient::runDownloadRecursive(const QString& remotePath, const QString& localPath)
{
    if (!initSftp()) return;

    // 1. Create local directory
    QDir().mkpath(localPath);

    // 2. Read remote directory
    m_sshMutex->lock();
    sftp_dir dir = sftp_opendir(m_sftp, remotePath.toUtf8().constData());
    if (!dir) {
        m_sshMutex->unlock();
        emit errorOccurred("Failed to open remote directory: " + remotePath);
        return;
    }

    sftp_attributes attr;
    while ((attr = sftp_readdir(m_sftp, dir)) != NULL) {
        QString name = QString::fromUtf8(attr->name);
        if (name == "." || name == "..") {
            sftp_attributes_free(attr);
            continue;
        }

        QString remoteSub = remotePath + "/" + name;
        QString localSub = localPath + "/" + name;

        if (attr->type == SSH_FILEXFER_TYPE_DIRECTORY) {
            sftp_attributes_free(attr);
            m_sshMutex->unlock();
            runDownloadRecursive(remoteSub, localSub);
            m_sshMutex->lock();
        } else {
            sftp_attributes_free(attr);
            m_sshMutex->unlock();
            runDownload(remoteSub, localSub);
            m_sshMutex->lock();
        }
    }

    sftp_closedir(dir);
    m_sshMutex->unlock();
}

void SftpClient::uploadFile(const QString& localPath, const QString& remotePath, bool skipExistCheck)
{
    if (skipExistCheck) {
        QtConcurrent::run([this, localPath, remotePath]() { this->runUpload(localPath, remotePath, true); });
        return;
    }

    QtConcurrent::run([this, localPath, remotePath]() {
        if (!initSftp()) return;
        m_sshMutex->lock();
        sftp_attributes attr = sftp_stat(m_sftp, remotePath.toUtf8().constData());
        m_sshMutex->unlock();
        if (attr) {
            sftp_attributes_free(attr);
            emit requestOverwrite(localPath, remotePath);
        } else {
            this->runUpload(localPath, remotePath, true);
        }
    });
}

void SftpClient::confirmUpload(const QString& localPath, const QString& remotePath, bool overwrite)
{
    if (overwrite) {
        QtConcurrent::run([this, localPath, remotePath]() { this->runUpload(localPath, remotePath, true); });
    }
}

void SftpClient::runUpload(const QString& localPath, const QString& remotePath, bool overwrite)
{
    if (!initSftp()) return;

    QFile localFile(localPath);
    if (!localFile.open(QIODevice::ReadOnly)) {
        emit errorOccurred("Failed to open local file for reading: " + localPath);
        return;
    }

    qint64 totalSize = localFile.size();
    emit operationStarted("Uploading: " + localPath);

    QMutexLocker locker(m_sshMutex);
    int flags = O_WRONLY | O_CREAT;
    if (overwrite) flags |= O_TRUNC;

    sftp_file file = sftp_open(m_sftp, remotePath.toUtf8().constData(), flags, 0644);
    if (!file) {
        localFile.close();
        emit errorOccurred("Failed to create remote file: " + remotePath);
        return;
    }

    char buffer[16384];
    qint64 bytesTotal = 0;
    qint64 nbytes;

    while ((nbytes = localFile.read(buffer, sizeof(buffer))) > 0) {
        int target = sftp_write(file, buffer, nbytes);
        if (target != nbytes) {
            emit errorOccurred("SFTP write error");
            break;
        }
        bytesTotal += nbytes;
        emit operationProgress("Uploading: " + localPath, bytesTotal, totalSize);
    }

    localFile.close();
    sftp_close(file);

    emit operationFinished("Uploading: " + localPath, true);
}

void SftpClient::deleteFile(const QString& remotePath)
{
    QtConcurrent::run([this, remotePath]() {
        if (!initSftp()) return;
        QMutexLocker locker(m_sshMutex);
        int rc = sftp_unlink(m_sftp, remotePath.toUtf8().constData());
        if (rc != SSH_OK) {
             emit errorOccurred("Failed to delete: " + remotePath);
        } else {
             emit operationFinished("Deleting: " + remotePath, true);
        }
    });
}

void SftpClient::createDirectory(const QString& path)
{
    QtConcurrent::run([this, path]() {
        if (!initSftp()) return;
        QMutexLocker locker(m_sshMutex);
        int rc = sftp_mkdir(m_sftp, path.toUtf8().constData(), 0755);
        if (rc != SSH_OK) {
             emit errorOccurred("Failed to create directory: " + path);
        } else {
             emit operationFinished("Creating directory: " + path, true);
        }
    });
}

void SftpClient::openInEditor(const QString& remotePath)
{
    QtConcurrent::run([this, remotePath]() {
        this->runOpenInEditor(remotePath);
    });
}

void SftpClient::runOpenInEditor(const QString& remotePath)
{
    QString fileName = QFileInfo(remotePath).fileName();
    QString tempPath = QDir::tempPath() + "/" + QUuid::createUuid().toString(QUuid::WithoutBraces) + "_" + fileName;
    
    // 1. Download to temp
    runDownload(remotePath, tempPath);
    
    // 2. Open in OS default editor
    if (QFileInfo::exists(tempPath)) {
        m_tempToRemote[tempPath] = remotePath;
        m_watcher->addPath(tempPath);
        QDesktopServices::openUrl(QUrl::fromLocalFile(tempPath));
    }
}
