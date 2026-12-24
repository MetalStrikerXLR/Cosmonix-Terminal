#include "terminal-renderer.h"

#include <QPainter>
#include <QReadLocker>
#include <QKeyEvent>
#include <QFontMetricsF>
#include <QDebug>
#include <QWheelEvent>
#include <QtMath> // For qFloor
#include <QGuiApplication>
#include <QClipboard>
#include <QCursor>
#include <QDesktopServices>
#include <QUrl>
#include <algorithm>

/**
 * @brief Constructs the QtQuick UI presentation layer for the terminal.
 * @param parent Optional visual QQuickItem parent.
 */
TerminalRenderer::TerminalRenderer(QQuickItem *parent)
    : QQuickPaintedItem(parent)
    , m_active(false)
    , m_scrollOffset(0)
{
    setFlag(ItemHasContents);
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton | Qt::MiddleButton);
    setAcceptHoverEvents(true);
    setFocusPolicy(Qt::StrongFocus);
    
    m_urlRegex = QRegularExpression(R"((https?|ftp|file|ssh)://[^\s<>"{}|\\^`\[\]\(\)]+|(mailto:[^\s<>"{}|\\^`\[\]\(\)]+))");
    
    m_font = QFont("JetBrains Mono", 12);
    m_font.setFixedPitch(true);
    m_font.setStyleHint(QFont::Monospace);
    
    m_blinkTimer = new QTimer(this);
    connect(m_blinkTimer, &QTimer::timeout, this, [this](){
        m_cursorVisible = !m_cursorVisible;
        update();
    });
    m_blinkTimer->start(500);

    m_updateTimer = new QTimer(this);
    m_updateTimer->setSingleShot(true);
    m_updateTimer->setInterval(16); // ~60fps
    connect(m_updateTimer, &QTimer::timeout, this, [this](){
        update();
    });

    // Watch for scrollback changes
    connect(this, &TerminalRenderer::bufferChanged, this, [this](){
        emit scrollbackChanged();
    });

    updateGridSize();
}

/**
 * @brief Destroys the TerminalRenderer.
 */
TerminalRenderer::~TerminalRenderer() = default;

TerminalBuffer *TerminalRenderer::buffer() const
{
    return m_buffer;
}

/**
 * @brief Sets the memory/logic buffer that this renderer should paint from.
 * 
 * Configures the event piping from the abstract buffer representation to
 * trigger automatic UI repaints and metrics recalculations (font scaling).
 * 
 * @param buffer Pointer to the target TerminalBuffer.
 */
void TerminalRenderer::setBuffer(TerminalBuffer *buffer)
{
    if (m_buffer != buffer) {
        if (m_buffer) {
            disconnect(m_buffer, &TerminalBuffer::bufferChanged, this, nullptr);
        }

        m_buffer = buffer;

        if (m_buffer) {
            connect(m_buffer, &TerminalBuffer::bufferChanged, this, [this]() { 
                m_updateTimer->start(); 
                emit scrollbackChanged();
            }, Qt::QueuedConnection);
            updateGridSize();
        }

        emit bufferChanged();
        update();
    }
}

bool TerminalRenderer::active() const
{
    return m_active;
}

void TerminalRenderer::setActive(bool active)
{
    if (m_active != active) {
        m_active = active;

        if (m_active) {
            setFocus(true);
        }

        emit activeChanged();
    }
}

void TerminalRenderer::setSearchVisible(bool visible)
{
    if (m_searchVisible != visible) {
        m_searchVisible = visible;

        if (!m_searchVisible) {
            m_searchMatches.clear();
            m_currentMatchIndex = -1;
            m_searchText.clear();
        }

        emit searchVisibleChanged();
        emit searchMatchesChanged();
        emit currentMatchChanged();

        update();
    }
}

int TerminalRenderer::searchMatchesCount() const
{
    return m_searchMatches.size();
}

int TerminalRenderer::currentMatchIndex() const
{
    return m_currentMatchIndex;
}

/**
 * @brief Executes a text search query over the entire visible and history buffer.
 * 
 * Highlights matching phrases and updates the internal index matching pointers.
 * Automatically scrolls to the first discovered match.
 * 
 * @param text The string queried by the user.
 * @param backward If true, defaults current match index to the last entry.
 */
void TerminalRenderer::find(const QString &text, bool backward)
{
    if (!m_buffer) {
        return;
    }

    m_searchMatches.clear();
    m_currentMatchIndex = -1;
    m_searchText = text;

    if (text.isEmpty()) {
        update();
        return;
    }

    QReadLocker locker(m_buffer->lock());

    const auto &history = m_buffer->historyLines();
    const auto &visible = m_buffer->visibleLines();
    int totalRows = history.size() + visible.size();

    for (int r = 0; r < totalRows; ++r) {
        const TerminalLine *linePtr = (r < history.size()) ? &history[r] : &visible[r - history.size()];
        QString lineText;

        for (const auto &tc : linePtr->chars) {
            if (tc.character == 0) {
                lineText.append(' ');
            }
            else {
                lineText.append(QString::fromUcs4(&tc.character, 1));
            }
        }

        int pos = lineText.indexOf(text, 0, Qt::CaseInsensitive);

        while (pos != -1) {
            m_searchMatches.append(SearchMatch{CellPos{pos, r}, CellPos{pos + (int)text.length(), r}});
            pos = lineText.indexOf(text, pos + 1, Qt::CaseInsensitive);
        }
    }

    if (!m_searchMatches.isEmpty()) {
        if (backward) {
            m_currentMatchIndex = m_searchMatches.size() - 1;
        }
        else {
            m_currentMatchIndex = 0;
        }

        // Scroll to match
        int matchRow = m_searchMatches[m_currentMatchIndex].start.row;
        int histSize = history.size();
        int curRows = rows();
        
        // If match is not in current view, scroll to it
        if (matchRow < histSize - m_scrollOffset || matchRow >= histSize - m_scrollOffset + curRows) {
            setScrollOffset(qBound(0, histSize - matchRow + curRows / 2, histSize));
        }
    }

    emit searchMatchesChanged();
    emit currentMatchChanged();

    update();
}

void TerminalRenderer::findNext()
{
    if (m_searchMatches.isEmpty()) {
        return;
    }

    m_currentMatchIndex = (m_currentMatchIndex + 1) % m_searchMatches.size();
    
    int matchRow = m_searchMatches[m_currentMatchIndex].start.row;
    int histSize = scrollback(); // Uses the function that locks buffer
    int curRows = rows();
    
    if (matchRow < histSize - m_scrollOffset || matchRow >= histSize - m_scrollOffset + curRows) {
        setScrollOffset(qBound(0, histSize - matchRow + curRows / 2, histSize));
    }

    emit currentMatchChanged();

    update();
}

void TerminalRenderer::findPrevious()
{
    if (m_searchMatches.isEmpty()) {
        return;
    }

    m_currentMatchIndex = (m_currentMatchIndex - 1 + m_searchMatches.size()) % m_searchMatches.size();
    
    int matchRow = m_searchMatches[m_currentMatchIndex].start.row;
    int histSize = scrollback();
    int curRows = rows();
    
    if (matchRow < histSize - m_scrollOffset || matchRow >= histSize - m_scrollOffset + curRows) {
        setScrollOffset(qBound(0, histSize - matchRow + curRows / 2, histSize));
    }

    emit currentMatchChanged();

    update();
}

int TerminalRenderer::scrollback() const
{
    if (!m_buffer) {
        return 0;
    }

    QReadLocker locker(m_buffer->lock());

    return m_buffer->historyLines().size();
}

int TerminalRenderer::scrollOffset() const
{
    return m_scrollOffset;
}

void TerminalRenderer::setScrollOffset(int offset)
{
    if (!m_buffer) {
        return;
    }

    int maxScroll = scrollback();
    int newOffset = qBound(0, offset, maxScroll);

    if (m_scrollOffset != newOffset) {
        m_scrollOffset = newOffset;
        emit scrollOffsetChanged();
        update();
    }
}

int TerminalRenderer::rows() const
{
    return m_buffer ? m_buffer->rowsUnsafe() : 0;
}

QString TerminalRenderer::hoveredUrl() const
{
    return m_hoveredUrl;
}

void TerminalRenderer::wheelEvent(QWheelEvent *event)
{
    if (event->modifiers() & Qt::ControlModifier) {
        int delta = event->angleDelta().y();
        qreal currentSize = m_font.pointSizeF();

        if (delta > 0) {
            currentSize += 1.0;
        }
        else if (delta < 0) {
            currentSize -= 1.0;
        }

        currentSize = qBound(6.0, currentSize, 72.0);
        if (qAbs(m_font.pointSizeF() - currentSize) > 0.1) {
            m_font.setPointSizeF(currentSize);
            updateGridSize();
            // Ensure scroll offset is still valid after grid size change
            setScrollOffset(m_scrollOffset); 
            update();
        }

        event->accept();
        return;
    }

    int delta = event->angleDelta().y();
    if (delta != 0) {
        setScrollOffset(m_scrollOffset + (delta > 0 ? 3 : -3));
    }

    event->accept();
}

void TerminalRenderer::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
    updateGridSize();
}

bool TerminalRenderer::hasSelection() const
{
    return m_selectionStart.isValid() && m_selectionEnd.isValid() && m_selectionStart != m_selectionEnd;
}

bool TerminalRenderer::searchVisible() const
{
    return m_searchVisible;
}

/**
 * @brief Copies arbitrarily selected range out of buffer into the system clipboard.
 */
void TerminalRenderer::copy()
{
    QString text = getSelectedText();
    if (!text.isEmpty()) {
        QGuiApplication::clipboard()->setText(text, QClipboard::Clipboard);
        // Also sync to PRIMARY on Linux
        if (QGuiApplication::clipboard()->supportsSelection()) {
            QGuiApplication::clipboard()->setText(text, QClipboard::Selection);
        }
    }
}

/**
 * @brief Invokes a paste from standard clipboard into the underlying session data pipe.
 * 
 * If Bracketed Paste Mode is active on the buffer, the ANSI boundary signals
 * are prepended and appended to explicitly differentiate pastes from physical typing.
 */
void TerminalRenderer::paste()
{
    QString text = QGuiApplication::clipboard()->text(QClipboard::Clipboard);
    if (!text.isEmpty()) {
        QByteArray data = text.toUtf8();
        if (m_buffer && m_buffer->bracketedPasteMode()) {
            data = "\x1B[200~" + data + "\x1B[201~";
        }

        emit sendData(data);
    }
}

void TerminalRenderer::selectAll()
{
    if (!m_buffer) {
        return;
    }

    QReadLocker locker(m_buffer->lock());

    m_selectionStart = {0, 0};
    m_selectionEnd = {m_buffer->colsUnsafe(), m_buffer->totalLines()}; // totalLines is history + visible
    // selectionEnd.row is used in absolute terms in my logic below, but let's be careful
    emit selectionChanged();
    update();
}

/**
 * @brief Clears everything currently visible and explicitly resets the logic buffer.
 */
void TerminalRenderer::clearTerminal()
{
    if (m_buffer) {
        m_buffer->clear();
    }
}

void TerminalRenderer::mousePressEvent(QMouseEvent *event)
{
    setFocus(true);

    if (!m_buffer) {
        return;
    }
    
    if (event->button() == Qt::LeftButton) {
        if (m_clickTimer.isValid() && m_clickTimer.elapsed() < 500) {
            m_clickCount++;
        }
        else {
            m_clickCount = 1;
        }

        m_clickTimer.start();

        if (m_buffer && (m_buffer->mouseTracking() || m_buffer->mouseButtonTracking() || m_buffer->mouseAnyTracking()) && !(event->modifiers() & Qt::ShiftModifier)) {
            sendMouseEvent(event, 0); // 0: press
            return;
        }

        CellPos pos = cellAt(event->position());
        if (m_clickCount == 1) {
            m_selectionStart = pos;
            m_selectionEnd = pos;
            m_selecting = true;
        }
        else if (m_clickCount == 2) {
            // Word selection
            QReadLocker locker(m_buffer->lock());

            const auto &history = m_buffer->historyLines();
            const auto &visible = m_buffer->visibleLines();
            const TerminalLine *linePtr = nullptr;

            if (pos.row < history.size()) {
                linePtr = &history[pos.row];
            }
            else if (pos.row < history.size() + visible.size()) {
                linePtr = &visible[pos.row - history.size()];
            }
            
            if (linePtr && pos.col < linePtr->chars.size()) {
                auto isSeparator = [](char32_t c) {
                    return c == ' ' || c == 0 || c == '\t' || c == '/' || c == '\\' || c == '(' || c == ')' || c == '"' || c == '\'' || c == '[' || c == ']' || c == '{' || c == '}' || c == '<' || c == '>' || c == ',' || c == ';' || c == ':';
                };
                
                int start = pos.col;
                while (start > 0 && !isSeparator(linePtr->chars[start - 1].character)) {
                    start--;
                }

                int end = pos.col;
                while (end < linePtr->chars.size() - 1 && !isSeparator(linePtr->chars[end + 1].character)) {
                    end++;
                }
                
                m_selectionStart = {start, pos.row};
                m_selectionEnd = {end + 1, pos.row};
            }
        }
        else if (m_clickCount >= 3) {
            // Line selection
            m_selectionStart = {0, pos.row};
            m_selectionEnd = {m_buffer->colsUnsafe(), pos.row};
        }
        
        emit selectionChanged();

        update();
    }
    else if (event->button() == Qt::RightButton) {
        emit contextMenuRequested(event->position().x(), event->position().y());
    }
    else if (event->button() == Qt::MiddleButton) {
        // Paste from selection/primary
        QString text = QGuiApplication::clipboard()->text(QClipboard::Selection);
        if (text.isEmpty()) {
            text = QGuiApplication::clipboard()->text(QClipboard::Clipboard);
        }

        if (!text.isEmpty()) {
            emit sendData(text.toUtf8());
        }
    }
    
    event->accept();
}

void TerminalRenderer::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_buffer) {
        return;
    }

    if (m_buffer && (m_buffer->mouseTracking() || m_buffer->mouseButtonTracking() || m_buffer->mouseAnyTracking()) && !(event->modifiers() & Qt::ShiftModifier)) {
        sendMouseEvent(event, 2); // 2: move
    }

    if (m_selecting) {
        CellPos pos = cellAt(event->position());
        if (pos.isValid() && pos != m_selectionEnd) {
            m_selectionEnd = pos;
            emit selectionChanged();
            update();
        }
    }

    updateUrlAt(event->position());
    event->accept();
}

void TerminalRenderer::mouseReleaseEvent(QMouseEvent *event)
{
    if (!m_buffer) {
        return;
    }

    if (m_buffer && (m_buffer->mouseTracking() || m_buffer->mouseButtonTracking() || m_buffer->mouseAnyTracking()) && !(event->modifiers() & Qt::ShiftModifier)) {
        sendMouseEvent(event, 1); // 1: release
        return;
    }

    m_selecting = false;
    if (hasSelection()) {
        // Auto-copy on selection release (common in terminals)
        QString text = getSelectedText();
        if (!text.isEmpty() && QGuiApplication::clipboard()->supportsSelection()) {
            QGuiApplication::clipboard()->setText(text, QClipboard::Selection);
        }
    }
    else if (!m_hoveredUrl.isEmpty() && event->button() == Qt::LeftButton) {
        QDesktopServices::openUrl(QUrl(m_hoveredUrl));
    }
    
    event->accept();
}

void TerminalRenderer::mouseDoubleClickEvent(QMouseEvent *event)
{
    // Double click handled in mousePressEvent via clickCount
    event->accept();
}

void TerminalRenderer::hoverMoveEvent(QHoverEvent *event)
{
    updateUrlAt(event->position());
}

void TerminalRenderer::hoverLeaveEvent(QHoverEvent *event)
{
    if (!m_hoveredUrl.isEmpty()) {
        m_hoveredUrl.clear();
        setCursor(QCursor(Qt::IBeamCursor));
        emit hoveredUrlChanged();
        update();
    }
}

void TerminalRenderer::keyPressEvent(QKeyEvent *event)
{
    QByteArray data;
    switch (event->key()) {
    case Qt::Key_Return: case Qt::Key_Enter: data = "\r"; break;
    case Qt::Key_Backspace: data = "\x7f"; break;
    case Qt::Key_Delete: data = "\x1b[3~"; break;
    case Qt::Key_Insert: data = "\x1b[2~"; break;
    case Qt::Key_Tab: data = "\t"; break;
    case Qt::Key_Escape: data = "\x1b"; break;
    case Qt::Key_Up: data = "\x1b[A"; break;
    case Qt::Key_Down: data = "\x1b[B"; break;
    case Qt::Key_Right: data = "\x1b[C"; break;
    case Qt::Key_Left: data = "\x1b[D"; break;
    case Qt::Key_C:
        if (event->modifiers() == (Qt::ControlModifier | Qt::ShiftModifier)) {
            copy();
            return;
        }
        data = event->text().toUtf8();
        break;
    case Qt::Key_V:
        if (event->modifiers() == (Qt::ControlModifier | Qt::ShiftModifier)) {
            paste();
            return;
        }
        data = event->text().toUtf8();
        break;
    default:
        data = event->text().toUtf8();
        break;
    }

    if (!data.isEmpty()) {
        emit sendData(data);
    }

    event->accept();
}

/**
 * @brief Master render loop triggered by Qt UI polling mechanics.
 * 
 * Iterates line by line down from `scrollOffset` calculating precise font 
 * metrics offsets and applying background, foreground, ANSI effects and cursor.
 * 
 * @param painter QPainter context established by QQuickPaintedItem.
 */
void TerminalRenderer::paint(QPainter *painter)
{
    if (!m_buffer) {
        return;
    }

    painter->fillRect(boundingRect(), "black");
    painter->setFont(m_font);
    
    // Acquire lock and take a quick snapshot of indices we need
    int bufferCols, bufferRows, cursorX, cursorY;

    QReadLocker locker(m_buffer->lock());

    bufferCols = m_buffer->colsUnsafe();
    bufferRows = m_buffer->rowsUnsafe();
    cursorX = m_buffer->cursorXUnsafe();
    cursorY = m_buffer->cursorYUnsafe();

    const auto &history = m_buffer->historyLines();
    const auto &visible = m_buffer->visibleLines();
    int totalHistoryH = history.size();

    CellPos selStart = m_selectionStart;
    CellPos selEnd = m_selectionEnd;

    if (selEnd < selStart) {
        std::swap(selStart, selEnd);
    }

    // Draw background and text for each visible cell
    for (int y = 0; y < bufferRows; ++y) {
        int absoluteRow = totalHistoryH - m_scrollOffset + y;
        int bufferIdx = absoluteRow;
        const TerminalLine *linePtr = nullptr;

        if (bufferIdx < 0) continue;
        if (bufferIdx < history.size()) {
            linePtr = &history[bufferIdx];
        }
        else if (bufferIdx < history.size() + visible.size()) {
            linePtr = &visible[bufferIdx - history.size()];
        }
        else {
            continue;
        }

        const auto &line = *linePtr;
        if (line.chars.isEmpty()) {
            continue;
        }

        // Track if we should underline current cell based on hovered range
        bool lineHasHoveredUrl = (m_hoveredUrlRange.row == absoluteRow);

        for (int x = 0; x < qMin(line.chars.size(), bufferCols); ++x) {
            const auto &tChar = line.chars[x];
            QRectF cellRect(x * m_charWidth, y * m_charHeight, m_charWidth, m_charHeight);

            // Check for selection
            bool selected = false;
            if (hasSelection()) {
                CellPos current = {x, absoluteRow};
                if (!(current < selStart) && (current < selEnd)) {
                    selected = true;
                }
            }

            // Check for URL underline
            bool underlined = lineHasHoveredUrl && m_hoveredUrlRange.contains(absoluteRow, x);

            // Check for search match
            int matchType = 0; // 0: none, 1: other, 2: current
            if (m_searchVisible && !m_searchMatches.isEmpty()) {
                for (int i = 0; i < m_searchMatches.size(); ++i) {
                    const auto &m = m_searchMatches[i];
                    if (absoluteRow == m.start.row && x >= m.start.col && x < m.end.col) {
                        matchType = (i == m_currentMatchIndex) ? 2 : 1;
                        break;
                    }
                }
            }

            // Background
            if (selected) {
                painter->fillRect(cellRect, QColor(0x3D, 0x5A, 0xFE)); // Selection color
            }
            else if (matchType == 2) {
                painter->fillRect(cellRect, QColor(0xFF, 0x98, 0x00)); // Current match (Orange)
            }
            else if (matchType == 1) {
                painter->fillRect(cellRect, QColor(0xFF, 0xD6, 0x00)); // Other matches (Yellow)
            }
            else if (tChar.background != Qt::transparent) {
                painter->fillRect(cellRect, tChar.background);
            }

            // Text
            if (tChar.character != ' ' && tChar.character != 0) {
                painter->setPen(selected || matchType > 0 ? Qt::white : tChar.foreground);
                painter->drawText(cellRect, Qt::AlignCenter, QString::fromUcs4(&tChar.character, 1));
            }

            // Draw underline for URL
            if (underlined && !selected) {
                painter->setPen(tChar.foreground);
                painter->drawLine(cellRect.bottomLeft(), cellRect.bottomRight());
            }
        }
    }

    // Draw Blinking Cursor
    if (m_cursorVisible && hasFocus() && m_scrollOffset == 0) {
        QRectF cursorRect(cursorX * m_charWidth, cursorY * m_charHeight, m_charWidth, m_charHeight);
        painter->fillRect(cursorRect, QColor(0x58, 0xA6, 0xFF));

        // Draw character under cursor inverted
        if (cursorY >= 0 && cursorY < visible.size()) {
            const auto &liveLine = visible[cursorY];
            if (cursorX >= 0 && cursorX < liveLine.chars.size()) {
                const auto &tChar = liveLine.chars[cursorX];
                if (tChar.character != ' ' && tChar.character != 0) {
                    painter->setPen(Qt::black); // Contrast against cursor color
                    painter->drawText(cursorRect, Qt::AlignCenter, QString::fromUcs4(&tChar.character, 1));
                }
            }
        }
    }
}

void TerminalRenderer::updateGridSize()
{
    QFontMetricsF fm(m_font);
    m_charWidth = fm.horizontalAdvance("W");
    m_charHeight = fm.height();

    if (m_charWidth <= 0 || m_charHeight <= 0) return;
    
    int newCols = qFloor(width() / m_charWidth);
    int newRows = qFloor(height() / m_charHeight);
    
    if (m_buffer && (newCols != m_buffer->colsUnsafe() || newRows != m_buffer->rowsUnsafe())) {
        m_buffer->resize(newCols, newRows);
        emit rowsChanged();
        emit scrollbackChanged();
    }
}

TerminalRenderer::CellPos TerminalRenderer::cellAt(const QPointF &pos) const
{
    if (m_charWidth <= 0 || m_charHeight <= 0 || !m_buffer) {
        return {};
    }
    
    int col = qFloor(pos.x() / m_charWidth);
    int row = qFloor(pos.y() / m_charHeight);
    
    QReadLocker locker(m_buffer->lock());

    int totalHistoryH = m_buffer->historyLines().size();
    int absoluteRow = totalHistoryH - m_scrollOffset + row;
    
    return { qBound(0, col, m_buffer->colsUnsafe() - 1), absoluteRow };
}

QString TerminalRenderer::getSelectedText() const
{
    if (!m_buffer || !hasSelection()) {
        return QString();
    }
    
    QReadLocker locker(m_buffer->lock());

    const auto &history = m_buffer->historyLines();
    const auto &visible = m_buffer->visibleLines();
    
    CellPos start = m_selectionStart;
    CellPos end = m_selectionEnd;

    if (end < start) {
        std::swap(start, end);
    }
    
    QString result;
    for (int r = start.row; r <= end.row; ++r) {
        const TerminalLine *linePtr = nullptr;
        if (r < history.size()) {
            linePtr = &history[r];
        }
        else if (r < history.size() + visible.size()) {
            linePtr = &visible[r - history.size()];
        }
        
        if (!linePtr) {
            continue;
        }
        
        int startCol = (r == start.row) ? start.col : 0;
        int endCol = (r == end.row) ? end.col : m_buffer->colsUnsafe();
        
        for (int c = startCol; c < endCol && c < linePtr->chars.size(); ++c) {
            char32_t ch = linePtr->chars[c].character;
            if (ch == 0) {
                result.append(' ');
            }
            else {
                result.append(QString::fromUcs4(&ch, 1));
            }
        }
        if (r < end.row) result.append('\n');
    }
    
    return result;
}

void TerminalRenderer::updateUrlAt(const QPointF &pos)
{
    CellPos cPos = cellAt(pos);

    if (!cPos.isValid() || !m_buffer) {
        return;
    }

    QReadLocker locker(m_buffer->lock());

    const auto &history = m_buffer->historyLines();
    const auto &visible = m_buffer->visibleLines();
    
    const TerminalLine *linePtr = nullptr;
    if (cPos.row < history.size()) {
        linePtr = &history[cPos.row];
    }
    else if (cPos.row < history.size() + visible.size()) {
        linePtr = &visible[cPos.row - history.size()];
    }
    
    if (!linePtr) {
        return;
    }

    QString lineText;
    for (const auto &tc : linePtr->chars) {
        if (tc.character == 0) lineText.append(' ');
        else lineText.append(QString::fromUcs4(&tc.character, 1));
    }

    auto match = m_urlRegex.globalMatch(lineText);
    QString foundUrl;
    UrlRange foundRange;

    while (match.hasNext()) {
        auto m = match.next();
        if (cPos.col >= m.capturedStart() && cPos.col < m.capturedEnd()) {
            foundUrl = m.captured();
            foundRange = { cPos.row, static_cast<int>(m.capturedStart()), static_cast<int>(m.capturedEnd()) };
            break;
        }
    }

    if (m_hoveredUrl != foundUrl || m_hoveredUrlRange.row != foundRange.row || m_hoveredUrlRange.startCol != foundRange.startCol) {
        m_hoveredUrl = foundUrl;
        m_hoveredUrlRange = foundRange;
        setCursor(QCursor(m_hoveredUrl.isEmpty() ? Qt::IBeamCursor : Qt::PointingHandCursor));
        emit hoveredUrlChanged();
        update();
    }
}

void TerminalRenderer::sendMouseEvent(QMouseEvent *event, int type)
{
    if (!m_buffer) {
        return;
    }
    
    int screenCol = qFloor(event->position().x() / m_charWidth) + 1;
    int screenRow = qFloor(event->position().y() / m_charHeight) + 1;
    
    // Bounds check
    screenCol = qBound(1, screenCol, qMax(1, m_buffer->colsUnsafe()));
    screenRow = qBound(1, screenRow, qMax(1, m_buffer->rowsUnsafe()));

    int button = 0;
    if (event->button() == Qt::RightButton) button = 2;
    else if (event->button() == Qt::MiddleButton) button = 1;

    if (type == 2) button += 32; // Motion flag
    
    // Modifiers
    if (event->modifiers() & Qt::ShiftModifier) button += 4;
    if (event->modifiers() & Qt::AltModifier) button += 8;
    if (event->modifiers() & Qt::ControlModifier) button += 16;

    QByteArray data;
    if (m_buffer->mouseSgrMode()) {
        char suffix = (type == 1) ? 'm' : 'M';
        data = QString("\x1B[<%1;%2;%3%4").arg(button).arg(screenCol).arg(screenRow).arg(suffix).toUtf8();
    }
    else {
        if (type == 1) button = 3; // Release
        data.append("\x1B[M");
        data.append((char)(qBound(0, button + 32, 255)));
        data.append((char)(qBound(0, screenCol + 32, 255)));
        data.append((char)(qBound(0, screenRow + 32, 255)));
    }

    emit sendData(data);
}
