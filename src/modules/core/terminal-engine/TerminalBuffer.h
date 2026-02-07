#ifndef TERMINAL_BUFFER_H
#define TERMINAL_BUFFER_H

#include <QObject>
#include <QStringList>
#include <QColor>
#include <QVector>
#include <QReadWriteLock>

struct TerminalChar {
    char32_t character = ' ';
    QColor foreground = Qt::white;
    QColor background = Qt::transparent;
    bool bold = false;
    bool italic = false;
    bool underline = false;
};

struct TerminalLine {
    QVector<TerminalChar> chars;
};

class TerminalBuffer : public QObject
{
    Q_OBJECT

public:
    explicit TerminalBuffer(int cols = 80, int rows = 24, QObject *parent = nullptr);

    ////////////////////////////////
    /// === BUFFER OPERATIONS === ///
    ////////////////////////////////

    void insertChar(char32_t c);
    void newLine();
    void backspace();
    void clear();
    void resize(int cols, int rows);
    
    void setCursorPos(int x, int y);
    void moveCursor(int dx, int dy);
    
    void setForeground(const QColor &color);
    void setBackground(const QColor &color);
    void setBold(bool bold);
    void resetAttributes();

    int cols() const;
    int rows() const;
    int cursorX() const;
    int cursorY() const;
    int totalLines() const;
    int scrollbackLimit() const { return m_scrollbackLimit; }

    // Use these for safe access in the renderer
    QReadWriteLock* lock() const { return &m_lock; }
    const QVector<TerminalLine>& historyLines() const { return m_historyLines; }
    const QVector<TerminalLine>& visibleLines() const { return m_visibleLines; }

signals:
    void bufferChanged();

private:
    int m_cols;
    int m_rows;
    int m_cursorX;
    int m_cursorY;
    int m_scrollbackLimit = 1000;

    QVector<TerminalLine> m_historyLines; // The scrollback buffer
    QVector<TerminalLine> m_visibleLines; // Current visible screen
    
    TerminalChar m_currentAttr;
    mutable QReadWriteLock m_lock;
};

#endif // TERMINAL_BUFFER_H
