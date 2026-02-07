#include "TerminalBuffer.h"
#include <QReadLocker>
#include <QWriteLocker>
#include <QDebug>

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
    
    // Ensure we have enough visible lines
    while (m_visibleLines.size() <= m_cursorY) {
        m_visibleLines.append(TerminalLine());
    }

    auto &line = m_visibleLines[m_cursorY];
    if (m_cursorX >= line.chars.size()) {
        line.chars.resize(m_cursorX + 1);
    }

    TerminalChar tChar = m_currentAttr;
    tChar.character = c;
    line.chars[m_cursorX] = tChar;

    m_cursorX++;
    if (m_cursorX >= m_cols) {
        locker.unlock();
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
        // Move top visible line to history
        if (!m_visibleLines.isEmpty()) {
            m_historyLines.append(m_visibleLines.takeFirst());
            if (m_historyLines.size() > m_scrollbackLimit) {
                m_historyLines.removeFirst();
            }
        }
        m_cursorY = m_rows - 1;
    }
    
    while (m_visibleLines.size() <= m_cursorY) {
        m_visibleLines.append(TerminalLine());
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
    m_visibleLines.clear();
    m_historyLines.clear();
    for (int i = 0; i < m_rows; ++i) {
        m_visibleLines.append(TerminalLine());
    }
    m_cursorX = 0;
    m_cursorY = 0;
    emit bufferChanged();
}

void TerminalBuffer::resize(int cols, int rows)
{
    QWriteLocker locker(&m_lock);
    if (cols == m_cols && rows == m_rows) return;

    m_cols = cols;
    m_rows = rows;

    // Adjust visible lines
    while (m_visibleLines.size() < m_rows) {
        m_visibleLines.append(TerminalLine());
    }
    while (m_visibleLines.size() > m_rows) {
        // If we shrink height, push bottom lines to history or just discard?
        // Usually, terminals push top visible to history
        m_historyLines.append(m_visibleLines.takeFirst());
        if (m_historyLines.size() > m_scrollbackLimit) m_historyLines.removeFirst();
    }

    m_cursorX = qBound(0, m_cursorX, m_cols - 1);
    m_cursorY = qBound(0, m_cursorY, m_rows - 1);
    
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

void TerminalBuffer::setForeground(const QColor &color)
{
    QWriteLocker locker(&m_lock);
    m_currentAttr.foreground = color;
}

void TerminalBuffer::setBackground(const QColor &color)
{
    QWriteLocker locker(&m_lock);
    m_currentAttr.background = color;
}

void TerminalBuffer::setBold(bool bold)
{
    QWriteLocker locker(&m_lock);
    m_currentAttr.bold = bold;
}

void TerminalBuffer::resetAttributes()
{
    QWriteLocker locker(&m_lock);
    m_currentAttr = TerminalChar();
}

int TerminalBuffer::cols() const { QReadLocker locker(&m_lock); return m_cols; }
int TerminalBuffer::rows() const { QReadLocker locker(&m_lock); return m_rows; }
int TerminalBuffer::cursorX() const { QReadLocker locker(&m_lock); return m_cursorX; }
int TerminalBuffer::cursorY() const { QReadLocker locker(&m_lock); return m_cursorY; }
int TerminalBuffer::totalLines() const { QReadLocker locker(&m_lock); return m_historyLines.size() + m_visibleLines.size(); }
