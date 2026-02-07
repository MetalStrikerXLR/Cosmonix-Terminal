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
    bool m_inEscape;
    bool m_inCSI;
    bool m_inOSC;
    QByteArray m_currentSequence;
};

#endif // ANSI_PARSER_H
