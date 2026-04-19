#ifndef IMAGEVIEW_H
#define IMAGEVIEW_H

#include <QLabel>
#include <QImage>
#include <QPoint>
#include <QPainterPath>
#include <QMenu>
#include <QAction>
#include <QList>

class ImageView : public QLabel
{
    Q_OBJECT

public:
    enum CutoutMode {
        Rectangle,
        Ellipse,
        Freehand
    };

    enum ViewType {
        Source,
        Target
    };

    explicit ImageView(ViewType type, QWidget *parent = nullptr);
    ~ImageView();

    void setImage(const QImage &image);
    void setCutoutMode(CutoutMode mode);
    void setCutoutImage(const QImage &image, const QPoint &offset);
    void setPastePosition(const QPoint &pos);

    QImage getImage() const;
    QImage getCutoutImage() const;
    QPainterPath getSelectionPath() const;
    QPoint getPastePosition() const;
    bool hasSelection() const;
    bool hasCutoutImage() const;

signals:
    void cutoutRequested();
    void pasteRequested();
    void cutoutImageMoved(const QPoint &newOffset);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    void drawSelection(QPainter &painter);
    void drawCutoutImage(QPainter &painter);
    QPoint mapToImage(const QPoint &point) const;
    QPoint mapFromImage(const QPoint &point) const;
    void updateDisplay();

    ViewType m_viewType;
    CutoutMode m_cutoutMode;
    
    QImage m_originalImage;
    QImage m_displayImage;
    QImage m_cutoutImage;
    
    QPoint m_startPoint;
    QPoint m_endPoint;
    QPoint m_lastPoint;
    QPoint m_cutoutOffset;
    QPoint m_pastePosition;
    
    QPainterPath m_selectionPath;
    QList<QPoint> m_freehandPoints;
    
    bool m_isSelecting;
    bool m_isMoving;
    bool m_hasSelection;
    bool m_hasCutoutImage;
    
    QMenu *m_contextMenu;
    QAction *m_cutoutAction;
    QAction *m_pasteAction;
    
    qreal m_scaleFactor;
};

#endif // IMAGEVIEW_H
