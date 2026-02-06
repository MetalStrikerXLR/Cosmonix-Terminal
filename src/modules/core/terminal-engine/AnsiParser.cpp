#include "AnsiParser.h"
#include <QDebug>

AnsiParser::AnsiParser(TerminalBuffer *buffer, QObject *parent)
    : QObject(parent)
    , m_buffer(buffer)
    , m_inEscape(false)
    , m_inCSI(false)
{
}

void AnsiParser::processData(const QByteArray &data)
{
    for (int i = 0; i < data.size(); ++i) {
        char c = data[i];

        if (m_inEscape) {
            if (m_inCSI) {
                m_currentSequence.append(c);
                // CSI sequences end with a character in the range 0x40-0x7E
                if (c >= 0x40 && c <= 0x7E) {
                    handleCSI(m_currentSequence);
                    m_inEscape = false;
                    m_inCSI = false;
                    m_currentSequence.clear();
                }
            } else {
                if (c == '[') {
                    m_inCSI = true;
                } else {
                    // Handle other ESC sequences (simplified)
                    handleEscapeSequence(QByteArray(1, c));
                    m_inEscape = false;
                }
            }
        } else {
            if (c == '\x1B') { // ESC
                m_inEscape = true;
                m_currentSequence.clear();
            } else if (c == '\n') {
                m_buffer->newLine();
            } else if (c == '\r') {
                m_buffer->setCursorPos(0, m_buffer->cursorY());
            } else if (c == '\b') {
                m_buffer->backspace();
            } else {
                m_buffer->insertChar(static_cast<char32_t>(static_cast<unsigned char>(c)));
            }
        }
    }
}

void AnsiParser::handleEscapeSequence(const QByteArray &seq)
{
    // Implementation for non-CSI escape sequences
}

void AnsiParser::handleCSI(const QByteArray &params)
{
    if (params.isEmpty()) return;
    char command = params.at(params.size() - 1);
    QByteArray data = params.left(params.size() - 1);
    
    // Split parameters by ';'
    QList<QByteArray> paramList = data.split(';');

    switch (command) {
        case 'm': // SGR - Select Graphic Rendition
            // Handle colors and text attributes
            break;
        case 'H': // CUP - Cursor Position
        case 'f':
            // Move cursor
            break;
        case 'A': // CUU - Cursor Up
            break;
        case 'B': // CUD - Cursor Down
            break;
        case 'C': // CUF - Cursor Forward
            break;
        case 'D': // CUB - Cursor Back
            break;
        case 'K': // EL - Erase in Line
            break;
        case 'J': // ED - Erase in Display
            break;
    }
}
