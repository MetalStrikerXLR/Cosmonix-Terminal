#ifndef TERMINAL_RENDERER_H
#define TERMINAL_RENDERER_H

#include <QQuickPaintedItem>
#include <QSGNode>
#include <QQmlEngine>
#include <QTimer>
#include <QFont>

#include <terminal-engine/TerminalBuffer.h>

class TerminalRenderer : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(TerminalBuffer* buffer READ buffer WRITE setBuffer NOTIFY bufferChanged FINAL)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged FINAL)

    Q_PROPERTY(int scrollback READ scrollback NOTIFY scrollbackChanged FINAL)
    Q_PROPERTY(int scrollOffset READ scrollOffset WRITE setScrollOffset NOTIFY scrollOffsetChanged FINAL)

public:
    explicit TerminalRenderer(QQuickItem *parent = nullptr);
    ~TerminalRenderer();

    TerminalBuffer* buffer() const { return m_buffer; }
    void setBuffer(TerminalBuffer *buffer);

    bool active() const { return m_active; }
    void setActive(bool active);

    int scrollback() const;
    int scrollOffset() const { return m_scrollOffset; }
    void setScrollOffset(int offset);

signals:
    void bufferChanged();
    void activeChanged();
    void sendData(const QByteArray &data);
    void scrollbackChanged();
    void scrollOffsetChanged();

protected:
    void paint(QPainter *painter) override;
    void keyPressEvent(QKeyEvent *event) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void mousePressEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    void updateGridSize();

    TerminalBuffer *m_buffer = nullptr;
    bool m_active = false;
    int m_scrollOffset = 0;
    
    // Rendering state
    QFont m_font;
    qreal m_charWidth = 0;
    qreal m_charHeight = 0;
    
    // Cursor blinking
    QTimer *m_blinkTimer;
    QTimer *m_updateTimer;
    bool m_cursorVisible = true;
};

#endif // TERMINAL_RENDERER_H
