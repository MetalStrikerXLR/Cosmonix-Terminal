#include "TerminalRenderer.h"
#include <QPainter>
#include <QReadLocker>
#include <QKeyEvent>
#include <QFontMetricsF>
#include <QDebug>
#include <QWheelEvent>
#include <QtMath> // For qFloor

TerminalRenderer::TerminalRenderer(QQuickItem *parent)
    : QQuickPaintedItem(parent)
    , m_active(false)
    , m_scrollOffset(0)
{
    setFlag(ItemHasContents);
    setAcceptedMouseButtons(Qt::LeftButton);
    setAcceptHoverEvents(true);
    setFocusPolicy(Qt::StrongFocus);
    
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

TerminalRenderer::~TerminalRenderer()
{
}

void TerminalRenderer::setBuffer(TerminalBuffer *buffer)
{
    if (m_buffer != buffer) {
        if (m_buffer) {
            disconnect(m_buffer, &TerminalBuffer::bufferChanged, this, nullptr);
        }
        m_buffer = buffer;
        if (m_buffer) {
            connect(m_buffer, &TerminalBuffer::bufferChanged, this, [this]() { m_updateTimer->start(); }, Qt::QueuedConnection);
            updateGridSize();
        }
        emit bufferChanged();
        update();
    }
}

void TerminalRenderer::setActive(bool active)
{
    if (m_active != active) {
        m_active = active;
        if (m_active) setFocus(true);
        emit activeChanged();
    }
}

int TerminalRenderer::scrollback() const
{
    if (!m_buffer) return 0;
    QReadLocker locker(m_buffer->lock());
    return m_buffer->historyLines().size();
}

void TerminalRenderer::setScrollOffset(int offset)
{
    if (!m_buffer) return;
    int maxScroll = scrollback();
    int newOffset = qBound(0, offset, maxScroll);
    if (m_scrollOffset != newOffset) {
        m_scrollOffset = newOffset;
        emit scrollOffsetChanged();
        update();
    }
}

void TerminalRenderer::wheelEvent(QWheelEvent *event)
{
    int delta = event->angleDelta().y();
    // Scroll 3 lines per notch
    int lines = delta / 40; 
    setScrollOffset(m_scrollOffset + lines);
    event->accept();
}

void TerminalRenderer::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
    updateGridSize();
}

void TerminalRenderer::mousePressEvent(QMouseEvent *event)
{
    setFocus(true);
    event->accept();
}

void TerminalRenderer::keyPressEvent(QKeyEvent *event)
{
    QByteArray data;
    switch (event->key()) {
        case Qt::Key_Return: case Qt::Key_Enter: data = "\r"; break;
        case Qt::Key_Backspace: data = "\x7f"; break;
        case Qt::Key_Tab: data = "\t"; break;
        case Qt::Key_Escape: data = "\x1b"; break;
        case Qt::Key_Up: data = "\x1b[A"; break;
        case Qt::Key_Down: data = "\x1b[B"; break;
        case Qt::Key_Right: data = "\x1b[C"; break;
        case Qt::Key_Left: data = "\x1b[D"; break;
        default:
            data = event->text().toUtf8();
            break;
    }

    if (!data.isEmpty()) {
        emit sendData(data);
    }
    event->accept();
}

void TerminalRenderer::paint(QPainter *painter)
{
    if (!m_buffer) return;

    painter->fillRect(boundingRect(), "black");
    painter->setFont(m_font);
    
    // Acquire lock and take a quick snapshot of indices we need
    int bufferCols, bufferRows, cursorX, cursorY;
    {
        QReadLocker locker(m_buffer->lock());
        bufferCols = m_buffer->colsUnsafe();
        bufferRows = m_buffer->rowsUnsafe();
        cursorX = m_buffer->cursorXUnsafe();
        cursorY = m_buffer->cursorYUnsafe();
        
        const auto &history = m_buffer->historyLines();
        const auto &visible = m_buffer->visibleLines();
        int totalHistoryH = history.size();

        // Draw background and text for each visible cell
        for (int y = 0; y < bufferRows; ++y) {
            int bufferIdx = totalHistoryH - m_scrollOffset + y;
            const TerminalLine *linePtr = nullptr;
            
            if (bufferIdx < 0) continue;
            if (bufferIdx < history.size()) {
                linePtr = &history[bufferIdx];
            } else if (bufferIdx < history.size() + visible.size()) {
                linePtr = &visible[bufferIdx - history.size()];
            } else {
                continue;
            }

            const auto &line = *linePtr;
            if (line.chars.isEmpty()) continue;

            for (int x = 0; x < qMin(line.chars.size(), bufferCols); ++x) {
                const auto &tChar = line.chars[x];
                QRectF cellRect(x * m_charWidth, y * m_charHeight, m_charWidth, m_charHeight);

                // Background
                if (tChar.background != Qt::transparent) {
                    painter->fillRect(cellRect, tChar.background);
                }

                // Text
                if (tChar.character != ' ' && tChar.character != 0) {
                    painter->setPen(tChar.foreground);
                    painter->drawText(cellRect, Qt::AlignCenter, QString::fromUcs4(&tChar.character, 1));
                }
            }
        }

        // Draw Blinking Cursor
        if (m_cursorVisible && hasFocus() && m_scrollOffset == 0) {
            QRectF cursorRect(cursorX * m_charWidth, cursorY * m_charHeight, m_charWidth, m_charHeight);
            painter->fillRect(cursorRect, QColor("#58A6FF")); 
            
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
}

void TerminalRenderer::updateGridSize()
{
    QFontMetricsF fm(m_font);
    m_charWidth = fm.horizontalAdvance("W");
    m_charHeight = fm.height();

    if (m_charWidth <= 0 || m_charHeight <= 0) return;
    
    int newCols = qFloor(width() / m_charWidth);
    int newRows = qFloor(height() / m_charHeight);
    
    if (m_buffer && (newCols != m_buffer->cols() || newRows != m_buffer->rows())) {
        m_buffer->resize(newCols, newRows);
        emit scrollbackChanged();
    }
}
