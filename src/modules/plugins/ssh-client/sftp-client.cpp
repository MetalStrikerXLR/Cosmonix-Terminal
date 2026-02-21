#include "sftp-client.h"

#include <QtConcurrent>
#include <QFileInfo>
#include <QDebug>
#include <fcntl.h>
#include <QDesktopServices>
#include <QUrl>
#include <QDir>
#include <QUuid>

/**
 * @brief Constructs the SFTP client manager.
 * @param sshMutex Pointer to the master SSH mutex defining thread locks.
 * @param parent Optional parent QObject.
 */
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

/**
 * @brief Destroys the SFTP client, safely terminating the internal SFTP session.
 */
SftpClient::~SftpClient()
{
    if (m_sftp) {
        QMutexLocker locker(m_sshMutex);
        sftp_free(m_sftp);
        m_sftp = nullptr;
    }
}

/**
 * @brief Sets the active libssh session instance to bind SFTP over.
 * @param ssh The authenticated libssh session.
 */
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

/**
 * @brief Initializes the SFTP subsystem over the active SSH channel.
 * @return True if initialization succeeds or was already active, false otherwise.
 */
bool SftpClient::initSftp()
{
    if (m_sftp) {
        return true;
    }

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

/**
 * @brief Retrieves a locked snapshot of all active transfer jobs.
 * @return List of TransferJob structs representing ongoing/queued uploads and downloads.
 */
QList<TransferJob> SftpClient::activeJobs()
{
    QMutexLocker locker(&m_jobsMutex);
    return m_jobs;
}

/**
 * @brief Updates the internal transfer progress metrics for a specific job.
 * @param id The unique job UUID.
 * @param progress Bytes transferred so far.
 * @param total Total expected file size.
 */
void SftpClient::updateJobProgress(const QString& id, qint64 progress, qint64 total)
{
    QMutexLocker locker(&m_jobsMutex);

    for (int i = 0; i < m_jobs.size(); ++i) {
        if (m_jobs[i].id == id) {
            m_jobs[i].progress = progress;
            m_jobs[i].size = total;
            m_jobs[i].status = "transferring";
            break;
        }
    }

    emit jobProgress(id, progress, total);
}

/**
 * @brief Finalizes a job state when a transfer completes or aborts.
 * @param id The unique job UUID.
 * @param success True if transfer completed cleanly.
 * @param error Error message string if success is false.
 */
void SftpClient::finalizeJob(const QString& id, bool success, const QString& error)
{
    QMutexLocker locker(&m_jobsMutex);

    for (int i = 0; i < m_jobs.size(); ++i) {
        if (m_jobs[i].id == id) {
            m_jobs[i].status = success ? "completed" : "error";
            m_jobs[i].error = error;
            break;
        }
    }

    emit jobFinished(id, success, error);
}

/**
 * @brief Asynchronously requests a remote directory listing.
 * @param path The remote absolute or relative path to list.
 */
void SftpClient::listDirectory(const QString& path)
{
    auto future = QtConcurrent::run([this, path]() {
        this->runListDir(path);
    });
    Q_UNUSED(future);
}

QString SftpClient::getHomeDirectory()
{
    if (!initSftp()) {
        return "/";
    }
    
    QMutexLocker locker(m_sshMutex);

    char* homePath = sftp_canonicalize_path(m_sftp, ".");
    if (homePath) {
        QString result = QString::fromUtf8(homePath);
        ssh_string_free_char(homePath);
        return result;
    }

    return "/";
}

/**
 * @brief Internal threaded runner for listing directories over SFTP.
 * @param path The target remote path.
 */
void SftpClient::runListDir(const QString& path)
{
    if (!initSftp()) {
        return;
    }

    emit operationStarted("Listing directory: " + path);

    QMutexLocker locker(m_sshMutex);
    
    // Canonicalize path to get absolute path (handles "." for home dir)
    QString resolvedPath = path;
    if (path == "." || path.isEmpty()) {
        char* canonical = sftp_canonicalize_path(m_sftp, ".");
        if (canonical) {
            resolvedPath = QString::fromUtf8(canonical);
            ssh_string_free_char(canonical);
        }
        else {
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

/**
 * @brief Queues an asynchronous file download from the remote host.
 * @param remotePath Absolute path to the remote origin file.
 * @param localPath Absolute path to the local destination file.
 */
void SftpClient::downloadFile(const QString& remotePath, const QString& localPath)
{
    QString jobId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    TransferJob job;
    job.id = jobId;
    job.fileName = QFileInfo(remotePath).fileName();
    job.source = remotePath;
    job.dest = localPath;
    job.isUpload = false;
    job.status = "queuing";

    QMutexLocker locker(&m_jobsMutex);
    m_jobs.append(job);

    emit jobAdded(jobId, job.fileName, false);

    auto future = QtConcurrent::run([this, remotePath, localPath, jobId]() {
        this->runDownload(remotePath, localPath, jobId);
    });
    Q_UNUSED(future);
}

/**
 * @brief Queues an asynchronous recursive directory download.
 * @param remotePath Absolute path to the remote origin directory.
 * @param localPath Absolute path to the local destination parent directory.
 */
void SftpClient::downloadDirectory(const QString& remotePath, const QString& localPath)
{
    auto future = QtConcurrent::run([this, remotePath, localPath]() {
        this->runDownloadRecursive(remotePath, localPath);
    });
    Q_UNUSED(future);
}

/**
 * @brief Internal threaded runner for executing a file download.
 * @param remotePath Remote origin file.
 * @param localPath Local destination file.
 * @param jobId The pre-allocated UUID for tracking tracking.
 */
void SftpClient::runDownload(const QString& remotePath, const QString& localPath, const QString& jobId)
{
    if (!initSftp()) {
        return;
    }

    emit operationStarted("Downloading: " + remotePath);

    QMutexLocker locker(m_sshMutex);

    sftp_file file = sftp_open(m_sftp, remotePath.toUtf8().constData(), O_RDONLY, 0);
    if (!file) {
        finalizeJob(jobId, false, "Failed to open remote file");
        emit errorOccurred("Failed to open remote file: " + remotePath);
        return;
    }

    sftp_attributes attr = sftp_fstat(file);
    qint64 totalSize = attr ? attr->size : 0;
    sftp_attributes_free(attr);

    QFile localFile(localPath);
    if (!localFile.open(QIODevice::WriteOnly)) {
        sftp_close(file);
        finalizeJob(jobId, false, "Failed to open local file for writing");
        emit errorOccurred("Failed to open local file for writing: " + localPath);
        return;
    }

    char buffer[16384];
    qint64 bytesTotal = 0;
    int nbytes;

    while ((nbytes = sftp_read(file, buffer, sizeof(buffer))) > 0) {
        localFile.write(buffer, nbytes);
        bytesTotal += nbytes;
        updateJobProgress(jobId, bytesTotal, totalSize);
        emit operationProgress("Downloading: " + remotePath, bytesTotal, totalSize);
    }

    localFile.close();
    sftp_close(file);

    if (nbytes < 0) {
        finalizeJob(jobId, false, "Error during SFTP read");
        emit errorOccurred("Error during SFTP read");
        emit operationFinished("Downloading: " + remotePath, false);
    }
    else {
        finalizeJob(jobId, true);
        emit operationFinished("Downloading: " + remotePath, true);
    }
}
void SftpClient::runDownloadRecursive(const QString& remotePath, const QString& localPath)
{
    if (!initSftp()) {
        return;
    }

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
        }
        else {
            sftp_attributes_free(attr);
            m_sshMutex->unlock();

            QString jobId = QUuid::createUuid().toString(QUuid::WithoutBraces);
            TransferJob job;
            job.id = jobId;
            job.fileName = name;
            job.source = remoteSub;
            job.dest = localSub;
            job.isUpload = false;
            job.status = "queuing";

            QMutexLocker locker(&m_jobsMutex);
            m_jobs.append(job);

            emit jobAdded(jobId, name, false);

            runDownload(remoteSub, localSub, jobId);
            m_sshMutex->lock();
        }
    }

    sftp_closedir(dir);
    m_sshMutex->unlock();
}

/**
 * @brief Queues an asynchronous file upload to the remote host.
 * @param localPath Absolute path to the local origin file.
 * @param remotePath Absolute path to the remote destination file.
 * @param skipExistCheck If true, bypasses prompt and overwrites immediately.
 */
void SftpClient::uploadFile(const QString& localPath, const QString& remotePath, bool skipExistCheck)
{
    QString jobId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    TransferJob job;
    job.id = jobId;
    job.fileName = QFileInfo(localPath).fileName();
    job.source = localPath;
    job.dest = remotePath;
    job.isUpload = true;
    job.status = "queuing";

    QMutexLocker locker(&m_jobsMutex);
    m_jobs.append(job);

    emit jobAdded(jobId, job.fileName, true);

    if (skipExistCheck) {
        auto future = QtConcurrent::run([this, localPath, remotePath, jobId]() {
            this->runUpload(localPath, remotePath, true, jobId);
        });
        Q_UNUSED(future);

        return;
    }

    auto future = QtConcurrent::run([this, localPath, remotePath, jobId]() {
        if (!initSftp()) {
            finalizeJob(jobId, false, "Failed to initialize SFTP");
            return;
        }

        m_sshMutex->lock();
        sftp_attributes attr = sftp_stat(m_sftp, remotePath.toUtf8().constData());
        m_sshMutex->unlock();

        if (attr) {
            sftp_attributes_free(attr);
            emit requestOverwrite(localPath, remotePath); // Need to handle jobId in confirmation too?
            // For now, if prompt happens, the job might hang or we just start a new one.
            // I'll update confirmUpload to take a jobId or just update the last queuing one?
            // Simpler: just replace the last job if confirms?
        }
        else {
            this->runUpload(localPath, remotePath, true, jobId);
        }
    });
    Q_UNUSED(future);
}

void SftpClient::confirmUpload(const QString& localPath, const QString& remotePath, bool overwrite)
{
    if (overwrite) {
        QString jobId;

        QMutexLocker locker(&m_jobsMutex);

        for (const auto& j : std::as_const(m_jobs)) {
            if (j.source == localPath && j.dest == remotePath && j.status == "queuing") {
                jobId = j.id;
                break;
            }
        }

        if (jobId.isEmpty()) {
            jobId = QUuid::createUuid().toString(QUuid::WithoutBraces); // fallback
        }

        auto future = QtConcurrent::run([this, localPath, remotePath, jobId]() {
            this->runUpload(localPath, remotePath, true, jobId);
        });
        Q_UNUSED(future);
    }
}

/**
 * @brief Internal threaded runner for executing a file upload.
 * @param localPath Local origin file.
 * @param remotePath Remote destination file.
 * @param overwrite True forces truncation.
 * @param jobId The tracking ID for this transfer.
 */
void SftpClient::runUpload(const QString& localPath, const QString& remotePath, bool overwrite, const QString& jobId)
{
    if (!initSftp()) {
        return;
    }

    QFile localFile(localPath);
    if (!localFile.open(QIODevice::ReadOnly)) {
        finalizeJob(jobId, false, "Failed to open local file for reading");
        emit errorOccurred("Failed to open local file for reading: " + localPath);
        return;
    }

    qint64 totalSize = localFile.size();
    emit operationStarted("Uploading: " + localPath);

    QMutexLocker locker(m_sshMutex);

    int flags = O_WRONLY | O_CREAT;
    if (overwrite) {
        flags |= O_TRUNC;
    }

    sftp_file file = sftp_open(m_sftp, remotePath.toUtf8().constData(), flags, 0644);
    if (!file) {
        localFile.close();
        finalizeJob(jobId, false, "Failed to create remote file");
        emit errorOccurred("Failed to create remote file: " + remotePath);
        return;
    }

    char buffer[16384];
    qint64 bytesTotal = 0;
    qint64 nbytes;

    while ((nbytes = localFile.read(buffer, sizeof(buffer))) > 0) {
        int target = sftp_write(file, buffer, nbytes);
        if (target != nbytes) {
            finalizeJob(jobId, false, "SFTP write error");
            emit errorOccurred("SFTP write error");
            break;
        }

        bytesTotal += nbytes;
        updateJobProgress(jobId, bytesTotal, totalSize);

        emit operationProgress("Uploading: " + localPath, bytesTotal, totalSize);
    }

    localFile.close();
    sftp_close(file);

    finalizeJob(jobId, true);
    emit operationFinished("Uploading: " + localPath, true);
}

/**
 * @brief Issues an asynchronous order to delete a file on the remote host.
 * @param remotePath Absolute path of the target to unlink.
 */
void SftpClient::deleteFile(const QString& remotePath)
{
    auto future = QtConcurrent::run([this, remotePath]() {
        if (!initSftp()) {
            return;
        }

        QMutexLocker locker(m_sshMutex);

        int rc = sftp_unlink(m_sftp, remotePath.toUtf8().constData());
        if (rc != SSH_OK) {
            emit errorOccurred("Failed to delete: " + remotePath);
        }
        else {
            emit operationFinished("Deleting: " + remotePath, true);
        }
    });
    Q_UNUSED(future);
}

/**
 * @brief Issues an asynchronous order to create a directory on the remote host.
 * @param path Absolute target path for the new directory.
 */
void SftpClient::createDirectory(const QString& path)
{
    auto future = QtConcurrent::run([this, path]() {
        if (!initSftp()) {
            return;
        }

        QMutexLocker locker(m_sshMutex);
        int rc = sftp_mkdir(m_sftp, path.toUtf8().constData(), 0755);

        if (rc != SSH_OK) {
            emit errorOccurred("Failed to create directory: " + path);
        }
        else {
            emit operationFinished("Creating directory: " + path, true);
        }
    });
    Q_UNUSED(future);
}

void SftpClient::openInEditor(const QString& remotePath)
{
    QString jobId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    TransferJob job;
    job.id = jobId;
    job.fileName = QFileInfo(remotePath).fileName();
    job.source = remotePath;
    job.dest = "temp";
    job.isUpload = false;
    job.status = "queuing";

    QMutexLocker locker(&m_jobsMutex);
    m_jobs.append(job);

    emit jobAdded(jobId, job.fileName, false);

    auto future = QtConcurrent::run([this, remotePath, jobId]() {
        this->runOpenInEditor(remotePath, jobId);
    });
    Q_UNUSED(future);
}

bool SftpClient::ready() const
{
    return m_ssh != nullptr;
}

void SftpClient::runOpenInEditor(const QString& remotePath, const QString& jobId)
{
    QString fileName = QFileInfo(remotePath).fileName();
    QString tempPath = QDir::tempPath() + "/" + QUuid::createUuid().toString(QUuid::WithoutBraces) + "_" + fileName;
    
    // 1. Download to temp
    runDownload(remotePath, tempPath, jobId);
    
    // 2. Open in OS default editor
    if (QFileInfo::exists(tempPath)) {
        m_tempToRemote[tempPath] = remotePath;
        m_watcher->addPath(tempPath);
        QDesktopServices::openUrl(QUrl::fromLocalFile(tempPath));
    }
}
