#ifndef TERMINAL_RENDERER_H
#define TERMINAL_RENDERER_H

#include <QQuickPaintedItem>
#include <QSGNode>
#include <QQmlEngine>
#include <QTimer>
#include <QFont>

#include <terminal-engine/TerminalBuffer.h>
#include <QRegularExpression>
#include <QElapsedTimer>

class TerminalRenderer : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(TerminalBuffer* buffer READ buffer WRITE setBuffer NOTIFY bufferChanged FINAL)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged FINAL)

    Q_PROPERTY(int scrollback READ scrollback NOTIFY scrollbackChanged FINAL)
    Q_PROPERTY(int scrollOffset READ scrollOffset WRITE setScrollOffset NOTIFY scrollOffsetChanged FINAL)
    Q_PROPERTY(int rows READ rows NOTIFY rowsChanged FINAL)
    Q_PROPERTY(QString hoveredUrl READ hoveredUrl NOTIFY hoveredUrlChanged FINAL)
    Q_PROPERTY(bool hasSelection READ hasSelection NOTIFY selectionChanged)
    Q_PROPERTY(QString selectedText READ getSelectedText NOTIFY selectionChanged)
    Q_PROPERTY(bool searchVisible READ searchVisible WRITE setSearchVisible NOTIFY searchVisibleChanged)
    Q_PROPERTY(int searchMatchesCount READ searchMatchesCount NOTIFY searchMatchesChanged FINAL)
    Q_PROPERTY(int currentMatchIndex READ currentMatchIndex NOTIFY currentMatchChanged FINAL)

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

    int rows() const { return m_buffer ? m_buffer->rowsUnsafe() : 0; }

    QString hoveredUrl() const { return m_hoveredUrl; }
    bool hasSelection() const;
    bool searchVisible() const { return m_searchVisible; }
    void setSearchVisible(bool visible);
    int searchMatchesCount() const { return m_searchMatches.size(); }
    int currentMatchIndex() const { return m_currentMatchIndex; }

    Q_INVOKABLE void copy();
    Q_INVOKABLE void paste();
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE void clearTerminal();
    Q_INVOKABLE void find(const QString &text, bool backward = false);
    Q_INVOKABLE void findNext();
    Q_INVOKABLE void findPrevious();

signals:
    void bufferChanged();
    void activeChanged();
    void sendData(const QByteArray &data);
    void scrollbackChanged();
    void scrollOffsetChanged();
    void rowsChanged();
    void hoveredUrlChanged();
    void selectionChanged();
    void contextMenuRequested(qreal x, qreal y);
    void searchVisibleChanged();
    void searchMatchesChanged();
    void currentMatchChanged();

protected:
    void paint(QPainter *painter) override;
    void keyPressEvent(QKeyEvent *event) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void hoverMoveEvent(QHoverEvent *event) override;
    void hoverLeaveEvent(QHoverEvent *event) override;

private:
    void updateGridSize();
    struct CellPos {
        int col = -1;
        int row = -1;
        bool isValid() const { return col >= 0 && row >= 0; }
        bool operator==(const CellPos &other) const { return col == other.col && row == other.row; }
        bool operator!=(const CellPos &other) const { return !(*this == other); }
        bool operator<(const CellPos &other) const {
            if (row != other.row) return row < other.row;
            return col < other.col;
        }
    };

    CellPos cellAt(const QPointF &pos) const;
    QString getSelectedText() const;
    void updateUrlAt(const QPointF &pos);
    void sendMouseEvent(QMouseEvent *event, int type); // 0: press, 1: release, 2: move

    TerminalBuffer *m_buffer = nullptr;
    bool m_active = false;
    int m_scrollOffset = 0;
    
    // Rendering state
    QFont m_font;
    qreal m_charWidth = 0;
    qreal m_charHeight = 0;
    
    // Selection state
    CellPos m_selectionStart;
    CellPos m_selectionEnd;
    bool m_selecting = false;
    int m_clickCount = 0;
    QElapsedTimer m_clickTimer;

    // URL detection
    QString m_hoveredUrl;
    struct UrlRange {
        int row = -1;
        int startCol = -1;
        int endCol = -1;
        bool contains(int r, int c) const {
            return r == row && c >= startCol && c < endCol;
        }
    } m_hoveredUrlRange;
    QRegularExpression m_urlRegex;

    // Cursor blinking
    QTimer *m_blinkTimer;
    QTimer *m_updateTimer;
    bool m_cursorVisible = true;

    // Search state
    struct SearchMatch {
        CellPos start;
        CellPos end;
    };
    QVector<SearchMatch> m_searchMatches;
    int m_currentMatchIndex = -1;
    bool m_searchVisible = false;
    QString m_searchText;
};

#endif // TERMINAL_RENDERER_H
