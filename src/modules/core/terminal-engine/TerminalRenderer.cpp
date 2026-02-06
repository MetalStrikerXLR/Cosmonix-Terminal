#include "TerminalRenderer.h"
#include <QSGSimpleRectNode>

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

    QSGNode *node = oldNode;
    if (!node) {
        node = new QSGNode;
    }

    // For now, this is a very simplified rendering. 
    // In a premium app, we would use a Glyph Cache and QSGGeometry.
    // For MVP, lets just clear the background.

    return node;
}
