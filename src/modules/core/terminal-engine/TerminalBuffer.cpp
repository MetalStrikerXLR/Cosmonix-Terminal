#include "TerminalBuffer.h"
#include <QReadLocker>
#include <QWriteLocker>

TerminalBuffer::TerminalBuffer(int cols, int rows, QObject *parent)
    : QObject(parent)
    , m_cols(cols)
    , m_rows(rows)
    , m_cursorX(0)
    , m_cursorY(0)
{
    clear();
}

void TerminalBuffer::insertChar(char32_t c)
{
    QWriteLocker locker(&m_lock);
    if (m_cursorY >= m_lines.size()) {
        m_lines.append(TerminalLine());
    }

    auto &line = m_lines[m_cursorY];
    if (m_cursorX >= line.chars.size()) {
        line.chars.resize(m_cursorX + 1);
    }

    TerminalChar tChar = m_currentAttr;
    tChar.character = c;
    line.chars[m_cursorX] = tChar;

    m_cursorX++;
    if (m_cursorX >= m_cols) {
        locker.unlock(); // Unlock before calling newLine which will lock again
        newLine();
    } else {
        emit bufferChanged();
    }
}

void TerminalBuffer::newLine()
{
    QWriteLocker locker(&m_lock);
    m_cursorX = 0;
    m_cursorY++;
    if (m_cursorY >= m_rows) {
        // Simple scrolling: remove first line, add new one at end
        m_lines.removeFirst();
        m_cursorY = m_rows - 1;
    }
    
    if (m_cursorY >= m_lines.size()) {
        m_lines.append(TerminalLine());
    }
    emit bufferChanged();
}

void TerminalBuffer::backspace()
{
    QWriteLocker locker(&m_lock);
    m_cursorX = qMax(0, m_cursorX - 1);
    emit bufferChanged();
}

void TerminalBuffer::clear()
{
    QWriteLocker locker(&m_lock);
    m_lines.clear();
    for (int i = 0; i < m_rows; ++i) {
        m_lines.append(TerminalLine());
    }
    m_cursorX = 0;
    m_cursorY = 0;
    emit bufferChanged();
}

void TerminalBuffer::setCursorPos(int x, int y)
{
    QWriteLocker locker(&m_lock);
    m_cursorX = qBound(0, x, m_cols - 1);
    m_cursorY = qBound(0, y, m_rows - 1);
    emit bufferChanged();
}

void TerminalBuffer::moveCursor(int dx, int dy)
{
    setCursorPos(m_cursorX + dx, m_cursorY + dy);
}

int TerminalBuffer::cols() const { QReadLocker locker(&m_lock); return m_cols; }
int TerminalBuffer::rows() const { QReadLocker locker(&m_lock); return m_rows; }
int TerminalBuffer::cursorX() const { QReadLocker locker(&m_lock); return m_cursorX; }
int TerminalBuffer::cursorY() const { QReadLocker locker(&m_lock); return m_cursorY; }
