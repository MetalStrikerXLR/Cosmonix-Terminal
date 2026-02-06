#ifndef TERMINAL_RENDERER_H
#define TERMINAL_RENDERER_H

#include <QQuickItem>
#include <QSGNode>
#include <QQmlEngine>

#include <terminal-engine/TerminalBuffer.h>

class TerminalRenderer : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(TerminalBuffer* buffer READ buffer WRITE setBuffer NOTIFY bufferChanged FINAL)

public:
    explicit TerminalRenderer(QQuickItem *parent = nullptr);

    TerminalBuffer* buffer() const { return m_buffer; }
    void setBuffer(TerminalBuffer *buffer);

protected:
    QSGNode* updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *) override;

signals:
    void bufferChanged();

private:
    TerminalBuffer *m_buffer = nullptr;
};

#endif // TERMINAL_RENDERER_H
