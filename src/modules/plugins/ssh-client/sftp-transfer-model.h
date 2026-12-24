#ifndef SFTP_TRANSFER_MODEL_H
#define SFTP_TRANSFER_MODEL_H

#include <QQmlEngine>
#include <QAbstractListModel>

#include <ssh-client/sftp-client.h>

class SftpTransferModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(SftpClient* client READ client WRITE setClient NOTIFY clientChanged)

public:
    enum TransferRoles {
        IdRole = Qt::UserRole + 1,
        FileNameRole,
        SourceRole,
        DestRole,
        ProgressRole,
        SizeRole,
        StatusRole,
        IsUploadRole,
        ErrorRole
    }; Q_ENUM(TransferRoles)

    explicit SftpTransferModel(QObject* parent = nullptr);
    ~SftpTransferModel();

    Q_INVOKABLE void clearFinished();
    Q_INVOKABLE void removeJob(const QString& id);

    SftpClient* client() const;
    void setClient(SftpClient* client);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

signals:
    void clientChanged();

private slots:
    void handleJobAdded(const QString& id, const QString& fileName, bool isUpload);
    void handleJobProgress(const QString& id, qint64 progress, qint64 total);
    void handleJobFinished(const QString& id, bool success, const QString& error);

private:
    SftpClient* m_client;
    QList<TransferJob> m_jobs;
};

#endif // SFTP_TRANSFER_MODEL_H
