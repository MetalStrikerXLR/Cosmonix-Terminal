#include "TerminalRenderer.h"
#include <QSGSimpleRectNode>
#include <QReadLocker>

TerminalRenderer::TerminalRenderer(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
}

void TerminalRenderer::setBuffer(TerminalBuffer *buffer)
{
    if (m_buffer != buffer) {
        if (m_buffer) {
            disconnect(m_buffer, &TerminalBuffer::bufferChanged, this, &TerminalRenderer::update);
        }
        m_buffer = buffer;
        if (m_buffer) {
            connect(m_buffer, &TerminalBuffer::bufferChanged, this, &TerminalRenderer::update);
        }
        emit bufferChanged();
        update();
    }
}

QSGNode* TerminalRenderer::updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *)
{
    if (!m_buffer) return oldNode;

    // Critical Section: Lock buffer for reading during paint node update
    QReadLocker locker(m_buffer->lock());

    QSGNode *node = oldNode;
    if (!node) {
        node = new QSGNode;
    }

    // Placeholder for actual character rendering logic
    // We would iterate through m_buffer->lines() here

    return node;
}
