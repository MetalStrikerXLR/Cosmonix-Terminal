#include "terminal-buffer.h"
#include <QReadLocker>
#include <QWriteLocker>
#include <QDebug>

/**
 * @brief Constructs the core terminal memory buffer.
 * @param cols Internal grid column width.
 * @param rows Internal grid row height.
 * @param parent Optional parent QObject.
 */
TerminalBuffer::TerminalBuffer(int cols, int rows, QObject *parent)
    : QObject(parent)
    , m_cols(cols)
    , m_rows(rows)
    , m_cursorX(0)
    , m_cursorY(0)
{
    clear();
}

/**
 * @brief Destroys the TerminalBuffer.
 */
TerminalBuffer::~TerminalBuffer() = default;

/**
 * @brief Inserts a valid UCS-4 character into the buffer at the cursor position.
 * 
 * Handles text wrapping rules and automatically tracks line wrapping metadata.
 * Optionally pushes characters right if in insert mode.
 * 
 * @param c The UCS-4 decoded character to insert.
 */
void TerminalBuffer::insertChar(char32_t c)
{
    // Filter out non-printable characters that reach this point
    if (c < 32 && c != 0) {
        return;
    }

    QWriteLocker locker(&m_lock);
    
    // Ensure we have enough visible lines
    while (m_visibleLines.size() <= m_cursorY) {
        m_visibleLines.append(TerminalLine());
    }

    auto &line = m_visibleLines[m_cursorY];
    
    TerminalChar tChar = m_currentAttr;
    tChar.character = c;

    if (m_insertMode) {
        // Shift characters to the right starting from cursor position
        if (m_cursorX < m_cols) {
            line.chars.insert(m_cursorX, tChar);

            if (line.chars.size() > m_cols) {
                line.chars.removeLast();
            }
        }
    }
    else {
        // Replacement Mode (Standard)
        if (m_cursorX >= line.chars.size()) {
            line.chars.resize(m_cursorX + 1);
        }

        line.chars[m_cursorX] = tChar;
    }

    m_cursorX++;
    if (m_cursorX >= m_cols) {
        line.wrapped = true;
        locker.unlock();
        newLine();
    }
    else {
        locker.unlock();
        if (!m_batchMode) {
            emit bufferChanged();
        }
    }
}

/**
 * @brief Forces a new line, returning the cursor X to 0 and dropping down Y.
 * 
 * Automatically shifts the oldest visible line into history if the cursor hits
 * the bottom terminal boundary, deleting history overflowing scrollback limits.
 */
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

    locker.unlock();

    if (!m_batchMode) {
        emit bufferChanged();
    }
}

/**
 * @brief Navigates the cursor backwards by one step horizontally.
 */
void TerminalBuffer::backspace()
{
    QWriteLocker locker(&m_lock);

    m_cursorX = qMax(0, m_cursorX - 1);

    locker.unlock();

    if (!m_batchMode) {
        emit bufferChanged();
    }
}

/**
 * @brief Resets the visible and history grid entirely and resets formatting.
 */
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

    locker.unlock();

    if (!m_batchMode)  {
        emit bufferChanged();
    }
}

/**
 * @brief Erases text on the current active line based on a modifier instruction.
 * @param mode 0=cursor to end, 1=start to cursor, 2=entire line.
 */
void TerminalBuffer::eraseLine(int mode)
{
    QWriteLocker locker(&m_lock);

    if (m_cursorY < 0 || m_cursorY >= m_visibleLines.size()) {
        return;
    }

    auto &line = m_visibleLines[m_cursorY];
    int start = 0;
    int end = m_cols;
    
    if (mode == 0) { // Cursor to end
        start = m_cursorX;
    }
    else if (mode == 1) { // Start to cursor
        end = qMin(m_cursorX + 1, m_cols);
    } // mode 2 is all (default)
    
    for (int i = start; i < end; ++i) {
        if (i < line.chars.size()) {
            line.chars[i] = TerminalChar();
        }
    }

    locker.unlock();

    if (!m_batchMode) {
        emit bufferChanged();
    }
}

/**
 * @brief Erases whole display blocks based on modifier instruction.
 * @param mode 2=entire screen reset.
 */
void TerminalBuffer::eraseDisplay(int mode)
{
    QWriteLocker locker(&m_lock);

    if (mode == 2) {
        m_visibleLines.clear();
        for (int i = 0; i < m_rows; ++i) {
            m_visibleLines.append(TerminalLine());
        }

        m_cursorX = 0;
        m_cursorY = 0;
    }

    // TODO: implement mode 0 (cursor to end) and 1 (start to cursor) if needed
    locker.unlock();

    if (!m_batchMode) {
        emit bufferChanged();
    }
}

void TerminalBuffer::deleteChars(int n)
{
    QWriteLocker locker(&m_lock);

    if (m_cursorY < 0 || m_cursorY >= m_visibleLines.size()) {
        return;
    }

    auto &line = m_visibleLines[m_cursorY];
    
    if (m_cursorX < line.chars.size()) {
        int count = qMin(n, (int)line.chars.size() - m_cursorX);
        line.chars.remove(m_cursorX, count);

        // Pad with empty chars to maintain consistency and avoid "tail" artifacts
        while (line.chars.size() < m_cols) {
            line.chars.append(TerminalChar());
        }
    }

    locker.unlock();

    if (!m_batchMode) {
        emit bufferChanged();
    }
}

void TerminalBuffer::insertChars(int n)
{
    QWriteLocker locker(&m_lock);

    if (m_cursorY < 0 || m_cursorY >= m_visibleLines.size()) {
        return;
    }

    auto &line = m_visibleLines[m_cursorY];
    int count = qMin(n, m_cols - m_cursorX);

    for (int i = 0; i < count; ++i) {
        line.chars.insert(m_cursorX, TerminalChar());
    }
    
    if (line.chars.size() > m_cols) {
        line.chars.resize(m_cols);
    }

    locker.unlock();

    if (!m_batchMode) {
        emit bufferChanged();
    }
}

/**
 * @brief Performs a terminal resize, wrapping and unwrapping history accurately.
 * 
 * Condenses or expands lines by tracking whether lines were naturally broken 
 * by standard returns or automatically wrapped by hitting edge thresholds.
 * 
 * @param cols The new target column width.
 * @param rows The new target row height.
 */
void TerminalBuffer::resize(int cols, int rows)
{
    QWriteLocker locker(&m_lock);

    int safeCols = qMax(1, cols);
    int safeRows = qMax(1, rows);

    if (safeCols == m_cols && safeRows == m_rows) {
        return;
    }

    // Linearize all characters from all lines (history + visible)
    // We only rejoin lines that were marked as 'wrapped'
    QVector<TerminalLine> allLines;
    allLines.reserve(m_historyLines.size() + m_visibleLines.size());
    allLines << m_historyLines << m_visibleLines;

    QVector<TerminalChar> stream;
    QVector<bool> hardBreaks; // Track where hard newlines occurred

    for (int i = 0; i < allLines.size(); ++i) {
        stream << allLines[i].chars;
        if (!allLines[i].wrapped) {
            hardBreaks.append(true);
        }
        else {
            hardBreaks.append(false);
        }
    }

    m_cols = safeCols;
    m_rows = safeRows;

    // Re-wrap the stream into new lines
    QVector<TerminalLine> newTotalLines;
    TerminalLine currentLine;
    
    for (int i = 0; i < allLines.size(); ++i) {
        const auto &oldLine = allLines[i];
        
        // Trim trailing empty chars for meaningful re-wrap
        int lastRealChar = -1;
        for (int j = oldLine.chars.size() - 1; j >= 0; --j) {
            if (oldLine.chars[j].character != 0 && oldLine.chars[j].character != ' ') {
                lastRealChar = j;
                break;
            }
        }

        int limit = oldLine.wrapped ? oldLine.chars.size() : (lastRealChar + 1);

        for (int j = 0; j < limit; ++j) {
            currentLine.chars.append(oldLine.chars[j]);
            if (currentLine.chars.size() >= m_cols) {
                currentLine.wrapped = true;
                newTotalLines.append(currentLine);
                currentLine = TerminalLine();
            }
        }
        
        if (!oldLine.wrapped) {
            currentLine.wrapped = false;
            newTotalLines.append(currentLine);
            currentLine = TerminalLine();
        }
    }

    if (!currentLine.chars.isEmpty()) {
        newTotalLines.append(currentLine);
    }

    // Split back into history and visible
    m_visibleLines.clear();
    int visibleCount = qMin((int)newTotalLines.size(), m_rows);
    if (newTotalLines.size() > m_rows) {
        m_historyLines = newTotalLines.mid(0, newTotalLines.size() - m_rows);
        m_visibleLines = newTotalLines.mid(newTotalLines.size() - m_rows);
    }
    else {
        m_historyLines.clear();
        m_visibleLines = newTotalLines;
    }

    // Ensure we have exactly m_rows in visible
    while (m_visibleLines.size() < m_rows) {
        m_visibleLines.append(TerminalLine());
    }

    if (m_visibleLines.size() > m_rows) {
        m_visibleLines.resize(m_rows);
    }

    m_cursorX = qBound(0, m_cursorX, m_cols - 1);
    m_cursorY = qBound(0, m_cursorY, m_rows - 1);
    
    locker.unlock();

    if (!m_batchMode) {
        emit bufferChanged();
    }
}

void TerminalBuffer::setCursorPos(int x, int y)
{
    QWriteLocker locker(&m_lock);

    m_cursorX = qBound(0, x, m_cols - 1);
    m_cursorY = qBound(0, y, m_rows - 1);

    locker.unlock();

    if (!m_batchMode) {
        emit bufferChanged();
    }
}

void TerminalBuffer::moveCursor(int dx, int dy)
{
    QWriteLocker locker(&m_lock);

    m_cursorX = qBound(0, m_cursorX + dx, m_cols - 1);
    m_cursorY = qBound(0, m_cursorY + dy, m_rows - 1);

    locker.unlock();

    if (!m_batchMode) {
        emit bufferChanged();
    }
}

void TerminalBuffer::saveCursor()
{
    QWriteLocker locker(&m_lock);

    m_savedX = m_cursorX;
    m_savedY = m_cursorY;
}

void TerminalBuffer::restoreCursor()
{
    QWriteLocker locker(&m_lock);

    m_cursorX = qBound(0, m_savedX, m_cols - 1);
    m_cursorY = qBound(0, m_savedY, m_rows - 1);

    locker.unlock();

    if (!m_batchMode) {
        emit bufferChanged();
    }
}

void TerminalBuffer::beginBatchUpdate()
{
    m_batchMode = true;
}

void TerminalBuffer::endBatchUpdate()
{
    m_batchMode = false;
    emit bufferChanged();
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

int TerminalBuffer::cols() const
{
    QReadLocker locker(&m_lock);
    return m_cols;
}

int TerminalBuffer::rows() const
{
    QReadLocker locker(&m_lock);
    return m_rows;
}

int TerminalBuffer::cursorX() const
{
    QReadLocker locker(&m_lock);
    return m_cursorX;
}

int TerminalBuffer::cursorY() const
{
    QReadLocker locker(&m_lock);
    return m_cursorY;
}

int TerminalBuffer::totalLines() const
{
    QReadLocker locker(&m_lock);
    return m_historyLines.size() + m_visibleLines.size();
}

int TerminalBuffer::scrollbackLimit() const
{
    return m_scrollbackLimit;
}

bool TerminalBuffer::mouseTracking() const
{
    return m_mouseTracking;
}

void TerminalBuffer::setMouseTracking(bool enable)
{
    m_mouseTracking = enable;
}

bool TerminalBuffer::mouseButtonTracking() const
{
    return m_mouseButtonTracking;
}

void TerminalBuffer::setMouseButtonTracking(bool enable)
{
    m_mouseButtonTracking = enable;
}

bool TerminalBuffer::mouseAnyTracking() const
{
    return m_mouseAnyTracking;
}

void TerminalBuffer::setMouseAnyTracking(bool enable)
{
    m_mouseAnyTracking = enable;
}

bool TerminalBuffer::mouseSgrMode() const
{
    return m_mouseSgrMode;
}

void TerminalBuffer::setMouseSgrMode(bool enable)
{
    m_mouseSgrMode = enable;
}

bool TerminalBuffer::bracketedPasteMode() const
{
    return m_bracketedPaste;
}

void TerminalBuffer::setBracketedPasteMode(bool enable)
{
    m_bracketedPaste = enable;
}

bool TerminalBuffer::insertMode() const
{
    return m_insertMode;
}

void TerminalBuffer::setInsertMode(bool enable)
{
    m_insertMode = enable;
}

const QVector<TerminalLine> &TerminalBuffer::historyLines() const
{
    return m_historyLines;
}

const QVector<TerminalLine> &TerminalBuffer::visibleLines() const
{
    return m_visibleLines;
}

QReadWriteLock *TerminalBuffer::lock() const
{
    return &m_lock;
}

int TerminalBuffer::colsUnsafe() const
{
    return m_cols;
}

int TerminalBuffer::rowsUnsafe() const
{
    return m_rows;
}

int TerminalBuffer::cursorXUnsafe() const
{
    return m_cursorX;
}

int TerminalBuffer::cursorYUnsafe() const
{
    return m_cursorY;
}
