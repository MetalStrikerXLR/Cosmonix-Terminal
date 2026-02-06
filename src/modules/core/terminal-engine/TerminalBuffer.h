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
    QColor background = Qt::black;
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
    
    void setCursorPos(int x, int y);
    void moveCursor(int dx, int dy);

    int cols() const;
    int rows() const;
    int cursorX() const;
    int cursorY() const;

    // Use these for safe access in the renderer
    QReadWriteLock* lock() const { return &m_lock; }
    const QVector<TerminalLine>& lines() const { return m_lines; }

signals:
    void bufferChanged();

private:
    int m_cols;
    int m_rows;
    int m_cursorX;
    int m_cursorY;

    QVector<TerminalLine> m_lines;
    TerminalChar m_currentAttr;
    mutable QReadWriteLock m_lock;
};

#endif // TERMINAL_BUFFER_H
