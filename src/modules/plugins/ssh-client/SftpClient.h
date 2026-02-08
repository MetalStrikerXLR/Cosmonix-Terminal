#ifndef SFTP_CLIENT_H
#define SFTP_CLIENT_H

#include <QObject>
#include <QVariantList>
#include <QDateTime>
#include <QMutex>
#include <libssh/libssh.h>
#include <libssh/sftp.h>
#include <QFileSystemWatcher>
#include <QUuid>

struct TransferJob {
    QString id;
    QString fileName;
    QString source;
    QString dest;
    qint64 size = 0;
    qint64 progress = 0;
    QString status; // "queuing", "transferring", "completed", "error"
    bool isUpload = true;
    QString error;
};

class SftpClient : public QObject
{
    Q_OBJECT

public:
    explicit SftpClient(QMutex* sshMutex, QObject* parent = nullptr);
    ~SftpClient();

    void setSshSession(ssh_session ssh);

    //////////////////////////
    //--- Core Interface ---//
    //////////////////////////

    Q_INVOKABLE void listDirectory(const QString& path);
    Q_INVOKABLE QString getHomeDirectory();
    Q_INVOKABLE void downloadFile(const QString& remotePath, const QString& localPath);
    Q_INVOKABLE void downloadDirectory(const QString& remotePath, const QString& localPath);
    Q_INVOKABLE void uploadFile(const QString& localPath, const QString& remotePath, bool skipExistCheck = false);
    Q_INVOKABLE void confirmUpload(const QString& localPath, const QString& remotePath, bool overwrite);
    Q_INVOKABLE void deleteFile(const QString& remotePath);
    Q_INVOKABLE void createDirectory(const QString& path);
    Q_INVOKABLE void openInEditor(const QString& remotePath);

    Q_PROPERTY(bool ready READ ready NOTIFY readyChanged)
    bool ready() const { return m_ssh != nullptr; }

    QList<TransferJob> activeJobs();

signals:
    void readyChanged();
    void directoryListed(const QString& path, const QVariantList& files);
    void operationStarted(const QString& description);
    void operationProgress(const QString& description, qint64 bytesRead, qint64 totalBytes);
    void operationFinished(const QString& description, bool success, const QString& error = "");
    void errorOccurred(const QString& message);
    void requestOverwrite(const QString& localPath, const QString& remotePath);

    // Job signals
    void jobAdded(const QString& id, const QString& fileName, bool isUpload);
    void jobProgress(const QString& id, qint64 progress, qint64 total);
    void jobFinished(const QString& id, bool success, const QString& error = "");
    void jobRemoved(const QString& id);

private:
    void runListDir(const QString& path);
    void runDownload(const QString& remotePath, const QString& localPath, const QString& jobId);
    void runDownloadRecursive(const QString& remotePath, const QString& localPath);
    void runUpload(const QString& localPath, const QString& remotePath, bool overwrite, const QString& jobId);
    void runOpenInEditor(const QString& remotePath, const QString& jobId);

    bool initSftp();
    void updateJobProgress(const QString& id, qint64 progress, qint64 total);
    void finalizeJob(const QString& id, bool success, const QString& error = "");

    ssh_session m_ssh;
    sftp_session m_sftp;
    QMutex* m_sshMutex;
    
    QFileSystemWatcher* m_watcher;
    QMap<QString, QString> m_tempToRemote;

    QList<TransferJob> m_jobs;
    QMutex m_jobsMutex;
};

#endif // SFTP_CLIENT_H
