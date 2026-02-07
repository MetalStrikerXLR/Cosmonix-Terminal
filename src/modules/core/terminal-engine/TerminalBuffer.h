#ifndef TERMINAL_BUFFER_H
#define TERMINAL_BUFFER_H

#include <QObject>
#include <QQmlEngine>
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
    bool wrapped = false; // True if this line wraps into the next one
};

class TerminalBuffer : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    explicit TerminalBuffer(int cols = 80, int rows = 24, QObject *parent = nullptr);

    ////////////////////////////////
    /// === BUFFER OPERATIONS === ///
    ////////////////////////////////

    void insertChar(char32_t c);
    void newLine();
    void backspace();
    void clear();
    void eraseLine(int mode); // 0: end, 1: start, 2: all
    void eraseDisplay(int mode); // 0: end, 1: start, 2: all
    void deleteChars(int n);
    void insertChars(int n);
    void resize(int cols, int rows);
    
    void setCursorPos(int x, int y);
    void moveCursor(int dx, int dy);

    void beginBatchUpdate();
    void endBatchUpdate();
    
    void setForeground(const QColor &color);
    void setBackground(const QColor &color);
    void setBold(bool bold);
    void resetAttributes();

    void saveCursor();
    void restoreCursor();

    int cols() const;
    int rows() const;
    int cursorX() const;
    int cursorY() const;
    int totalLines() const;
    int scrollbackLimit() const { return m_scrollbackLimit; }

    bool mouseTracking() const { return m_mouseTracking; }
    void setMouseTracking(bool enable) { m_mouseTracking = enable; }
    
    bool mouseButtonTracking() const { return m_mouseButtonTracking; }
    void setMouseButtonTracking(bool enable) { m_mouseButtonTracking = enable; }
    
    bool mouseAnyTracking() const { return m_mouseAnyTracking; }
    void setMouseAnyTracking(bool enable) { m_mouseAnyTracking = enable; }
    
    bool mouseSgrMode() const { return m_mouseSgrMode; }
    void setMouseSgrMode(bool enable) { m_mouseSgrMode = enable; }
    
    bool bracketedPasteMode() const { return m_bracketedPaste; }
    void setBracketedPasteMode(bool enable) { m_bracketedPaste = enable; }

    bool insertMode() const { return m_insertMode; }
    void setInsertMode(bool enable) { m_insertMode = enable; }

    // Use these for safe access in the renderer
    QReadWriteLock* lock() const { return &m_lock; }
    
    // Performance: Unsafe versions to be called when lock is already held
    int colsUnsafe() const { return m_cols; }
    int rowsUnsafe() const { return m_rows; }
    int cursorXUnsafe() const { return m_cursorX; }
    int cursorYUnsafe() const { return m_cursorY; }

    const QVector<TerminalLine>& historyLines() const { return m_historyLines; }
    const QVector<TerminalLine>& visibleLines() const { return m_visibleLines; }

signals:
    void bufferChanged();

private:
    int m_cols;
    int m_rows;
    int m_cursorX;
    int m_cursorY;
    int m_savedX = 0;
    int m_savedY = 0;
    int m_scrollbackLimit = 1000;

    QVector<TerminalLine> m_historyLines; // The scrollback buffer
    QVector<TerminalLine> m_visibleLines; // Current visible screen
    
    TerminalChar m_currentAttr;
    mutable QReadWriteLock m_lock;
    bool m_batchMode = false;

    // Interactive modes
    bool m_mouseTracking = false;
    bool m_mouseButtonTracking = false;
    bool m_mouseAnyTracking = false;
    bool m_mouseSgrMode = false;
    bool m_bracketedPaste = false;
    bool m_insertMode = false;
};

#endif // TERMINAL_BUFFER_H
