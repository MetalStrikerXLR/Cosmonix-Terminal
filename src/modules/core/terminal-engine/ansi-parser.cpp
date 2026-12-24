#include "ansi-parser.h"

#include <QColor>

namespace {
const QColor ansiColors[] = {
    QColor(0x00, 0x00, 0x00), QColor(0xcd, 0x00, 0x00), QColor(0x00, 0xcd, 0x00), QColor(0xcd, 0xcd, 0x00),
    QColor(0x00, 0x00, 0xee), QColor(0xcd, 0x00, 0xcd), QColor(0x00, 0xcd, 0xcd), QColor(0xe5, 0xe5, 0xe5),
    QColor(0x7f, 0x7f, 0x7f), QColor(0xff, 0x00, 0x00), QColor(0x00, 0xff, 0x00), QColor(0xff, 0xff, 0x00),
    QColor(0x5c, 0x5c, 0xff), QColor(0xff, 0x00, 0xff), QColor(0x00, 0xff, 0xff), QColor(0xff, 0xff, 0xff)
};
}

/**
 * @brief Constructs a new AnsiParser tied to a specific buffer.
 * @param buffer The TerminalBuffer instance to output parsed sequences to.
 * @param parent Optional parent QObject.
 */
AnsiParser::AnsiParser(TerminalBuffer *buffer, QObject *parent)
    : QObject(parent)
    , m_buffer(buffer)
    , m_inEscape(false)
    , m_inCSI(false)
    , m_inOSC(false)
{
}

/**
 * @brief Destroys the AnsiParser.
 */
AnsiParser::~AnsiParser() = default;

/**
 * @brief Processes incoming raw byte data and parses ANSI escape sequences.
 * 
 * Iterates through the provided byte array, intercepting control sequences
 * (CSI, OSC, etc) and applying standard character insertions directly to the buffer.
 * 
 * @param data The raw data chunk received from the shell stream.
 */
void AnsiParser::processData(const QByteArray &data)
{
    m_buffer->beginBatchUpdate();
    for (int i = 0; i < data.size(); ++i) {
        char c = data[i];

        if (m_inOSC) {
            if (c == '\x07' || (c == '\\' && !m_currentSequence.isEmpty() && m_currentSequence.endsWith('\x1B'))) {
                m_inOSC = false;
                m_inEscape = false;
                m_currentSequence.clear();
            }
            else {
                if (m_currentSequence.size() < 1024) {
                    m_currentSequence.append(c);
                }
            }

            continue;
        }

        if (m_inEscape) {
            if (m_inCSI) {
                m_currentSequence.append(c);
                if (c >= 0x40 && c <= 0x7E) {
                    handleCSI(m_currentSequence);
                    m_inEscape = false;
                    m_inCSI = false;
                    m_currentSequence.clear();
                }
            }
            else {
                if (c == '[') {
                    m_inCSI = true;
                }
                else if (c == ']') {
                    m_inOSC = true;
                    m_currentSequence.clear();
                }
                else if (c == '(' || c == ')') {
                    // Character set selection, eat next char
                    // We don't change state but stay in escape mode for one more char
                    continue; 
                }
                else {
                    handleEscapeSequence(QByteArray(1, c));
                    m_inEscape = false;
                }
            }
        }
        else {
            if (c == '\x1B') {
                m_inEscape = true;
                m_currentSequence.clear();
            }
            else if (c == '\n') {
                m_buffer->newLine();
            }
            else if (c == '\r') {
                m_buffer->setCursorPos(0, m_buffer->cursorY());
            }
            else if (c == '\b') {
                m_buffer->backspace();
            }
            else if (c == '\t') {
                int nextTab = (m_buffer->cursorX() / 8 + 1) * 8;
                m_buffer->setCursorPos(nextTab, m_buffer->cursorY());
            }
            else if ((unsigned char)c >= 32) {
                m_buffer->insertChar(static_cast<char32_t>(static_cast<unsigned char>(c)));
            }
        }
    }
    m_buffer->endBatchUpdate();
}

/**
 * @brief Evaluates a standard escape sequence (non-CSI).
 * @param seq The sequence characters following the initial ESC.
 */
void AnsiParser::handleEscapeSequence(const QByteArray &seq)
{
    if (seq == "D") { // Index
        m_buffer->newLine();
    }
    else if (seq == "M") { // Reverse Index
        m_buffer->moveCursor(0, -1);
    }
    else if (seq == "c") { // Reset
        m_buffer->clear();
        m_buffer->resetAttributes();
    }
}

/**
 * @brief Evaluates Control Sequence Introducer (CSI) commands contextually.
 * 
 * Parses commands to manipulate cursor position, erase screen areas,
 * change text formatting (SGR), and toggle private terminal modes.
 * 
 * @param params The fully parsed parameter block terminating with a command char.
 */
void AnsiParser::handleCSI(const QByteArray &params)
{
    if (params.isEmpty()) return;
    char command = params.at(params.size() - 1);
    QByteArray data = params.left(params.size() - 1);
    QList<QByteArray> paramList = data.split(';');

    auto getParam = [&](int index, int def) {
        if (index >= paramList.size() || paramList[index].isEmpty()) return def;
        return paramList[index].toInt();
    };

    switch (command) {
    case 'm': { // SGR
        if (paramList.isEmpty()) {
            m_buffer->resetAttributes();
            break;
        }

        for (int i = 0; i < paramList.size(); ++i) {
            int code = paramList[i].toInt();
            if (code == 0) m_buffer->resetAttributes();
            else if (code == 1) m_buffer->setBold(true);
            else if (code == 22) m_buffer->setBold(false);
            else if (code >= 30 && code <= 37) m_buffer->setForeground(ansiColors[code - 30]);
            else if (code >= 90 && code <= 97) m_buffer->setForeground(ansiColors[code - 90 + 8]);
            else if (code == 39) m_buffer->setForeground(Qt::white);
            else if (code >= 40 && code <= 47) m_buffer->setBackground(ansiColors[code - 40]);
            else if (code >= 100 && code <= 107) m_buffer->setBackground(ansiColors[code - 100 + 8]);
            else if (code == 49) m_buffer->setBackground(Qt::transparent);
        }

        break;
    }
    case 'H': // CUP
    case 'f': {
        int row = getParam(0, 1) - 1;
        int col = getParam(1, 1) - 1;
        m_buffer->setCursorPos(col, row);
        break;
    }
    case 'A': m_buffer->moveCursor(0, -getParam(0, 1)); break;  // CUU
    case 'B': m_buffer->moveCursor(0, getParam(0, 1)); break;   // CUD
    case 'C': m_buffer->moveCursor(getParam(0, 1), 0); break;   // CUF
    case 'D': m_buffer->moveCursor(-getParam(0, 1), 0); break;  // CUB
    case 'J': m_buffer->eraseDisplay(getParam(0, 0)); break;    // ED - Erase in Display
    case 'K': m_buffer->eraseLine(getParam(0, 0)); break;       // EL - Erase in Line
    case 'P': m_buffer->deleteChars(getParam(0, 1)); break;     // DCH - Delete Character
    case '@': m_buffer->insertChars(getParam(0, 1)); break;     // ICH - Insert Character
    case 'h': // SM (Set Mode)
    case 'l': { // RM (Reset Mode)
        bool set = (command == 'h');
        bool privateMode = data.startsWith('?');
        QByteArray modesData = privateMode ? data.mid(1) : data;
        QList<QByteArray> modes = modesData.split(';');

        for (const auto &m : std::as_const(modes)) {
            int mode = m.toInt();
            if (privateMode) {
                switch (mode) {
                case 1000: m_buffer->setMouseTracking(set); break;
                case 1002: m_buffer->setMouseButtonTracking(set); break;
                case 1003: m_buffer->setMouseAnyTracking(set); break;
                case 1006: m_buffer->setMouseSgrMode(set); break;
                case 2004: m_buffer->setBracketedPasteMode(set); break;
                }
            }
            else {
                switch (mode) {
                case 4: m_buffer->setInsertMode(set); break;
                }
            }
        }

        break;
    }
    }
}
