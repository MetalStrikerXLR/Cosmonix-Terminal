#include "TerminalRenderer.h"
#include <QPainter>
#include <QReadLocker>
#include <QKeyEvent>
#include <QFontMetricsF>
#include <QDebug>

TerminalRenderer::TerminalRenderer(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setFlag(ItemHasContents, true);
    setAcceptedMouseButtons(Qt::LeftButton);
    setAcceptHoverEvents(true);
    setFocus(true);

    m_font = QFont("JetBrains Mono", 12);
    m_font.setStyleHint(QFont::Monospace);
    m_font.setFixedPitch(true);
    
    m_cursorTimer = new QTimer(this);
    m_cursorTimer->setInterval(500);
    connect(m_cursorTimer, &QTimer::timeout, this, [this]() {
        m_cursorVisible = !m_cursorVisible;
        update();
    });
    m_cursorTimer->start();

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
            connect(m_buffer, &TerminalBuffer::bufferChanged, this, [this]() { update(); });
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

void TerminalRenderer::updateGridSize()
{
    QFontMetricsF fm(m_font);
    m_charWidth = fm.horizontalAdvance("W");
    m_charHeight = fm.height();

    if (m_buffer && width() > 0 && height() > 0) {
        int cols = static_cast<int>(width() / m_charWidth);
        int rows = static_cast<int>(height() / m_charHeight);
        if (cols > 0 && rows > 0) {
            m_buffer->resize(cols, rows);
        }
    }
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

    painter->setFont(m_font);
    
    QReadLocker locker(m_buffer->lock());
    const auto &visibleLines = m_buffer->visibleLines();
    
    // Draw background and text for each cell
    for (int y = 0; y < visibleLines.size(); ++y) {
        const auto &line = visibleLines[y];
        for (int x = 0; x < line.chars.size(); ++x) {
            const auto &tChar = line.chars[x];
            QRectF cellRect(x * m_charWidth, y * m_charHeight, m_charWidth, m_charHeight);

            // Background
            if (tChar.background != Qt::transparent) {
                painter->fillRect(cellRect, tChar.background);
            }

            // Text
            if (tChar.character != ' ') {
                painter->setPen(tChar.foreground);
                painter->drawText(cellRect, Qt::AlignCenter, QString::fromUcs4(&tChar.character, 1));
            }
        }
    }

    // Draw Blinking Cursor
    if (m_cursorVisible && hasActiveFocus()) {
        QRectF cursorRect(m_buffer->cursorX() * m_charWidth, 
                          m_buffer->cursorY() * m_charHeight, 
                          m_charWidth, m_charHeight);
        painter->setOpacity(0.7);
        painter->fillRect(cursorRect, QColor("#58A6FF"));
        painter->setOpacity(1.0);
    }
}
