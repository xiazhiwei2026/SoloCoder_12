#include "imageview.h"
#include <QPainter>
#include <QMouseEvent>
#include <QContextMenuEvent>
#include <QDebug>
#include <QApplication>
#include <QRectF>

ImageView::ImageView(ViewType type, QWidget *parent)
    : QLabel(parent),
      m_viewType(type),
      m_cutoutMode(Rectangle),
      m_isSelecting(false),
      m_isMoving(false),
      m_hasSelection(false),
      m_hasCutoutImage(false),
      m_scaleFactor(1.0)
{
    setMinimumSize(400, 300);
    setAlignment(Qt::AlignCenter);
    setMouseTracking(true);
    
    m_contextMenu = new QMenu(this);
    
    if (m_viewType == Source) {
        m_cutoutAction = m_contextMenu->addAction("抠图");
        connect(m_cutoutAction, &QAction::triggered, this, &ImageView::cutoutRequested);
    } else {
        m_pasteAction = m_contextMenu->addAction("叠加");
        connect(m_pasteAction, &QAction::triggered, this, &ImageView::pasteRequested);
    }
    
    setStyleSheet("QLabel { background-color: #f0f0f0; border: 1px solid #cccccc; }");
}

ImageView::~ImageView()
{
}

void ImageView::setImage(const QImage &image)
{
    m_originalImage = image;
    m_hasSelection = false;
    m_selectionPath = QPainterPath();
    updateDisplay();
}

void ImageView::setCutoutMode(CutoutMode mode)
{
    m_cutoutMode = mode;
    if (m_hasSelection) {
        m_hasSelection = false;
        m_selectionPath = QPainterPath();
        update();
    }
}

void ImageView::setCutoutImage(const QImage &image, const QPoint &offset)
{
    m_cutoutImage = image;
    m_cutoutOffset = offset;
    m_hasCutoutImage = !image.isNull();
    update();
}

void ImageView::setPastePosition(const QPoint &pos)
{
    m_pastePosition = pos;
}

QImage ImageView::getImage() const
{
    return m_originalImage;
}

QImage ImageView::getCutoutImage() const
{
    return m_cutoutImage;
}

QPainterPath ImageView::getSelectionPath() const
{
    return m_selectionPath;
}

QPoint ImageView::getPastePosition() const
{
    return m_pastePosition;
}

bool ImageView::hasSelection() const
{
    return m_hasSelection;
}

bool ImageView::hasCutoutImage() const
{
    return m_hasCutoutImage;
}

void ImageView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        QPoint imagePos = mapToImage(event->pos());
        
        if (m_viewType == Target && m_hasCutoutImage) {
            QRect cutoutRect(m_cutoutOffset, m_cutoutImage.size());
            QRect scaledCutoutRect(
                mapFromImage(cutoutRect.topLeft()),
                cutoutRect.size() * m_scaleFactor
            );
            
            if (scaledCutoutRect.contains(event->pos())) {
                m_isMoving = true;
                m_lastPoint = event->pos();
                setCursor(Qt::ClosedHandCursor);
                return;
            }
        }
        
        if (m_viewType == Source && !m_originalImage.isNull()) {
            m_isSelecting = true;
            m_startPoint = imagePos;
            m_endPoint = imagePos;
            m_freehandPoints.clear();
            m_freehandPoints.append(imagePos);
            m_hasSelection = false;
            m_selectionPath = QPainterPath();
            update();
        }
    }
    
    QLabel::mousePressEvent(event);
}

void ImageView::mouseMoveEvent(QMouseEvent *event)
{
    if (m_isMoving && m_hasCutoutImage) {
        QPoint delta = event->pos() - m_lastPoint;
        QPoint imageDelta = QPoint(
            delta.x() / m_scaleFactor,
            delta.y() / m_scaleFactor
        );
        
        m_cutoutOffset += imageDelta;
        m_lastPoint = event->pos();
        emit cutoutImageMoved(m_cutoutOffset);
        update();
        return;
    }
    
    if (m_isSelecting && m_viewType == Source) {
        QPoint imagePos = mapToImage(event->pos());
        m_endPoint = imagePos;
        
        if (m_cutoutMode == Freehand) {
            m_freehandPoints.append(imagePos);
        }
        
        update();
    }
    
    if (m_viewType == Target && m_hasCutoutImage) {
        QRect cutoutRect(m_cutoutOffset, m_cutoutImage.size());
        QRect scaledCutoutRect(
            mapFromImage(cutoutRect.topLeft()),
            cutoutRect.size() * m_scaleFactor
        );
        
        if (scaledCutoutRect.contains(event->pos())) {
            setCursor(Qt::OpenHandCursor);
        } else {
            setCursor(Qt::ArrowCursor);
        }
    }
    
    QLabel::mouseMoveEvent(event);
}

void ImageView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        if (m_isMoving) {
            m_isMoving = false;
            setCursor(Qt::ArrowCursor);
        }
        
        if (m_isSelecting && m_viewType == Source) {
            m_isSelecting = false;
            
            QPoint imagePos = mapToImage(event->pos());
            m_endPoint = imagePos;
            
            switch (m_cutoutMode) {
                case Rectangle: {
                    QRect rect(m_startPoint, m_endPoint);
                    if (QApplication::keyboardModifiers() & Qt::ShiftModifier) {
                        int size = qMax(rect.width(), rect.height());
                        rect = QRect(rect.topLeft(), QSize(size, size));
                    }
                    m_selectionPath.addRect(rect.normalized());
                    break;
                }
                case Ellipse: {
                    QRect rect(m_startPoint, m_endPoint);
                    if (QApplication::keyboardModifiers() & Qt::ShiftModifier) {
                        int size = qMax(rect.width(), rect.height());
                        rect = QRect(rect.topLeft(), QSize(size, size));
                    }
                    m_selectionPath.addEllipse(rect.normalized());
                    break;
                }
                case Freehand: {
                    if (m_freehandPoints.size() >= 2) {
                        m_freehandPoints.append(m_freehandPoints.first());
                        m_selectionPath.moveTo(m_freehandPoints.first());
                        for (int i = 1; i < m_freehandPoints.size(); ++i) {
                            m_selectionPath.lineTo(m_freehandPoints[i]);
                        }
                        m_selectionPath.closeSubpath();
                    }
                    break;
                }
            }
            
            m_hasSelection = !m_selectionPath.isEmpty();
            m_pastePosition = m_selectionPath.boundingRect().toRect().topLeft();
            update();
        }
    }
    
    QLabel::mouseReleaseEvent(event);
}

void ImageView::paintEvent(QPaintEvent *event)
{
    QLabel::paintEvent(event);
    
    if (!m_originalImage.isNull()) {
        updateDisplay();
    }
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    if (m_hasSelection && m_viewType == Source) {
        drawSelection(painter);
    }
    
    if (m_hasCutoutImage && m_viewType == Target) {
        drawCutoutImage(painter);
    }
}

void ImageView::contextMenuEvent(QContextMenuEvent *event)
{
    if (m_viewType == Source && m_hasSelection) {
        m_contextMenu->exec(event->globalPos());
    } else if (m_viewType == Target) {
        m_pastePosition = mapToImage(event->pos());
        m_contextMenu->exec(event->globalPos());
    }
    
    QLabel::contextMenuEvent(event);
}

void ImageView::drawSelection(QPainter &painter)
{
    if (m_selectionPath.isEmpty()) {
        if (m_isSelecting) {
            switch (m_cutoutMode) {
                case Rectangle: {
                    QRect rect(m_startPoint, m_endPoint);
                    if (QApplication::keyboardModifiers() & Qt::ShiftModifier) {
                        int size = qMax(rect.width(), rect.height());
                        rect = QRect(rect.topLeft(), QSize(size, size));
                    }
                    QPainterPath tempPath;
                    tempPath.addRect(rect.normalized());
                    painter.setPen(QPen(Qt::red, 2, Qt::DashLine));
                    painter.setBrush(Qt::NoBrush);
                    
                    QPainterPath scaledPath;
                    for (int i = 0; i < tempPath.elementCount(); ++i) {
                        const QPainterPath::Element &e = tempPath.elementAt(i);
                        QPointF scaledPoint(e.x * m_scaleFactor + (width() - m_originalImage.width() * m_scaleFactor) / 2,
                                           e.y * m_scaleFactor + (height() - m_originalImage.height() * m_scaleFactor) / 2);
                        if (i == 0) {
                            scaledPath.moveTo(scaledPoint);
                        } else {
                            scaledPath.lineTo(scaledPoint);
                        }
                    }
                    painter.drawPath(scaledPath);
                    break;
                }
                case Ellipse: {
                    QRect rect(m_startPoint, m_endPoint);
                    if (QApplication::keyboardModifiers() & Qt::ShiftModifier) {
                        int size = qMax(rect.width(), rect.height());
                        rect = QRect(rect.topLeft(), QSize(size, size));
                    }
                    QPainterPath tempPath;
                    tempPath.addEllipse(rect.normalized());
                    painter.setPen(QPen(Qt::red, 2, Qt::DashLine));
                    painter.setBrush(Qt::NoBrush);
                    
                    QTransform transform;
                    transform.translate((width() - m_originalImage.width() * m_scaleFactor) / 2,
                                       (height() - m_originalImage.height() * m_scaleFactor) / 2);
                    transform.scale(m_scaleFactor, m_scaleFactor);
                    painter.drawPath(transform.map(tempPath));
                    break;
                }
                case Freehand: {
                    if (m_freehandPoints.size() >= 2) {
                        painter.setPen(QPen(Qt::red, 2, Qt::DashLine));
                        painter.setBrush(Qt::NoBrush);
                        
                        QPoint offset(
                            (width() - m_originalImage.width() * m_scaleFactor) / 2,
                            (height() - m_originalImage.height() * m_scaleFactor) / 2
                        );
                        
                        for (int i = 1; i < m_freehandPoints.size(); ++i) {
                            QPoint p1 = m_freehandPoints[i-1] * m_scaleFactor + offset;
                            QPoint p2 = m_freehandPoints[i] * m_scaleFactor + offset;
                            painter.drawLine(p1, p2);
                        }
                    }
                    break;
                }
            }
        }
        return;
    }
    
    painter.setPen(QPen(Qt::red, 2, Qt::DashLine));
    painter.setBrush(Qt::NoBrush);
    
    QTransform transform;
    transform.translate((width() - m_originalImage.width() * m_scaleFactor) / 2,
                       (height() - m_originalImage.height() * m_scaleFactor) / 2);
    transform.scale(m_scaleFactor, m_scaleFactor);
    painter.drawPath(transform.map(m_selectionPath));
}

void ImageView::drawCutoutImage(QPainter &painter)
{
    if (m_cutoutImage.isNull()) {
        return;
    }
    
    QPoint offset(
        (width() - m_originalImage.width() * m_scaleFactor) / 2,
        (height() - m_originalImage.height() * m_scaleFactor) / 2
    );
    
    QPoint drawPos = m_cutoutOffset * m_scaleFactor + offset;
    QSize drawSize = m_cutoutImage.size() * m_scaleFactor;
    
    painter.drawImage(QRect(drawPos, drawSize), m_cutoutImage);
}

QPoint ImageView::mapToImage(const QPoint &point) const
{
    if (m_originalImage.isNull()) {
        return point;
    }
    
    QPoint offset(
        (width() - m_originalImage.width() * m_scaleFactor) / 2,
        (height() - m_originalImage.height() * m_scaleFactor) / 2
    );
    
    QPoint imagePoint(
        (point.x() - offset.x()) / m_scaleFactor,
        (point.y() - offset.y()) / m_scaleFactor
    );
    
    imagePoint.setX(qMax(0, qMin(imagePoint.x(), m_originalImage.width() - 1)));
    imagePoint.setY(qMax(0, qMin(imagePoint.y(), m_originalImage.height() - 1)));
    
    return imagePoint;
}

QPoint ImageView::mapFromImage(const QPoint &point) const
{
    QPoint offset(
        (width() - m_originalImage.width() * m_scaleFactor) / 2,
        (height() - m_originalImage.height() * m_scaleFactor) / 2
    );
    
    return point * m_scaleFactor + offset;
}

void ImageView::updateDisplay()
{
    if (m_originalImage.isNull()) {
        setPixmap(QPixmap());
        return;
    }
    
    QSize availableSize = size();
    qreal scaleX = availableSize.width() / (qreal)m_originalImage.width();
    qreal scaleY = availableSize.height() / (qreal)m_originalImage.height();
    m_scaleFactor = qMin(scaleX, scaleY);
    
    QSize scaledSize = m_originalImage.size() * m_scaleFactor;
    setPixmap(QPixmap::fromImage(m_originalImage.scaled(
        scaledSize,
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation
    )));
}
