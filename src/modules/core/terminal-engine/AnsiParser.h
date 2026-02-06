#ifndef ANSI_PARSER_H
#define ANSI_PARSER_H

#include <QObject>
#include <QByteArray>
#include <terminal-engine/TerminalBuffer.h>

class AnsiParser : public QObject
{
    Q_OBJECT

public:
    explicit AnsiParser(TerminalBuffer *buffer, QObject *parent = nullptr);

    ///////////////////////////////////
    /// === DATA PROCESSING ===  ///
    ///////////////////////////////////

    void processData(const QByteArray &data);

private:
    void handleEscapeSequence(const QByteArray &seq);
    void handleCSI(const QByteArray &params);

    TerminalBuffer *m_buffer;
    QByteArray m_currentSequence;
    bool m_inEscape;
    bool m_inCSI;
};

#endif // ANSI_PARSER_H
