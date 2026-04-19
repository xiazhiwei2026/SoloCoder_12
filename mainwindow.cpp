#include "mainwindow.h"
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QPainter>
#include <QTransform>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUI();
    setupConnections();
    resize(1000, 700);
    setWindowTitle("抠图工具");
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUI()
{
    centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    
    mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);
    
    splitter = new QSplitter(Qt::Horizontal, centralWidget);
    
    sourceView = new ImageView(ImageView::Source, this);
    sourceView->setText("请加载原图");
    
    targetView = new ImageView(ImageView::Target, this);
    targetView->setText("请加载目标图");
    
    splitter->addWidget(sourceView);
    splitter->addWidget(targetView);
    splitter->setSizes(QList<int>() << 500 << 500);
    
    mainLayout->addWidget(splitter);
    
    QToolBar *toolBar = addToolBar("工具栏");
    toolBar->setMovable(false);
    
    loadSourceBtn = new QPushButton("加载原图", this);
    loadTargetBtn = new QPushButton("加载目标图", this);
    
    cutoutModeCombo = new QComboBox(this);
    cutoutModeCombo->addItem("矩形抠图");
    cutoutModeCombo->addItem("椭圆形抠图");
    cutoutModeCombo->addItem("自由抠图");
    
    finishBtn = new QPushButton("完成", this);
    
    toolBar->addWidget(loadSourceBtn);
    toolBar->addWidget(loadTargetBtn);
    toolBar->addSeparator();
    toolBar->addWidget(cutoutModeCombo);
    toolBar->addSeparator();
    toolBar->addWidget(finishBtn);
    
    statusBar()->showMessage("就绪 - 请先加载原图和目标图");
}

void MainWindow::setupConnections()
{
    connect(loadSourceBtn, &QPushButton::clicked, this, &MainWindow::onLoadSourceImage);
    connect(loadTargetBtn, &QPushButton::clicked, this, &MainWindow::onLoadTargetImage);
    connect(cutoutModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onCutoutModeChanged);
    connect(finishBtn, &QPushButton::clicked, this, &MainWindow::onFinishClicked);
    
    connect(sourceView, &ImageView::cutoutRequested, this, &MainWindow::onCutoutClicked);
    connect(targetView, &ImageView::pasteRequested, this, &MainWindow::onPasteClicked);
    connect(targetView, &ImageView::cutoutImageMoved, this, [this](const QPoint &newOffset) {
        cutoutOffset = newOffset;
    });
}

void MainWindow::onCutoutModeChanged(int index)
{
    ImageView::CutoutMode mode;
    switch (index) {
        case 0:
            mode = ImageView::Rectangle;
            break;
        case 1:
            mode = ImageView::Ellipse;
            break;
        case 2:
            mode = ImageView::Freehand;
            break;
        default:
            mode = ImageView::Rectangle;
    }
    
    sourceView->setCutoutMode(mode);
    statusBar()->showMessage(QString("已选择: %1").arg(cutoutModeCombo->currentText()));
}

void MainWindow::onLoadSourceImage()
{
    QString filePath = QFileDialog::getOpenFileName(
        this,
        "选择原图",
        QString(),
        "图像文件 (*.png *.jpg *.jpeg *.bmp *.gif)"
    );
    
    if (!filePath.isEmpty()) {
        QImage image;
        if (image.load(filePath)) {
            sourceView->setImage(image);
            statusBar()->showMessage(QString("已加载原图: %1").arg(filePath));
        } else {
            QMessageBox::critical(this, "错误", "无法加载图像文件");
        }
    }
}

void MainWindow::onLoadTargetImage()
{
    QString filePath = QFileDialog::getOpenFileName(
        this,
        "选择目标图",
        QString(),
        "图像文件 (*.png *.jpg *.jpeg *.bmp *.gif)"
    );
    
    if (!filePath.isEmpty()) {
        QImage image;
        if (image.load(filePath)) {
            targetView->setImage(image);
            statusBar()->showMessage(QString("已加载目标图: %1").arg(filePath));
        } else {
            QMessageBox::critical(this, "错误", "无法加载图像文件");
        }
    }
}

void MainWindow::onCutoutClicked()
{
    if (!sourceView->hasSelection()) {
        QMessageBox::information(this, "提示", "请先在原图中选择一个区域");
        return;
    }
    
    QImage sourceImage = sourceView->getImage();
    QPainterPath selectionPath = sourceView->getSelectionPath();
    QRect boundingRect = selectionPath.boundingRect().toRect();
    
    if (boundingRect.isValid() && boundingRect.intersects(sourceImage.rect())) {
        QRect intersectRect = boundingRect.intersected(sourceImage.rect());
        
        QImage cutoutImage(intersectRect.size(), QImage::Format_ARGB32);
        cutoutImage.fill(Qt::transparent);
        
        QPainter painter(&cutoutImage);
        painter.setRenderHint(QPainter::Antialiasing);
        
        QTransform transform;
        transform.translate(-intersectRect.x(), -intersectRect.y());
        
        QPainterPath translatedPath = transform.map(selectionPath);
        
        painter.setClipPath(translatedPath);
        painter.drawImage(0, 0, sourceImage, intersectRect.x(), intersectRect.y(), intersectRect.width(), intersectRect.height());
        
        painter.end();
        
        currentCutout = cutoutImage;
        cutoutOffset = intersectRect.topLeft();
        
        statusBar()->showMessage("抠图完成，可以在目标图上叠加");
        QMessageBox::information(this, "提示", "抠图成功！请在目标图上右键选择\"叠加\"");
    } else {
        QMessageBox::warning(this, "警告", "选择区域无效");
    }
}

void MainWindow::onPasteClicked()
{
    if (currentCutout.isNull()) {
        QMessageBox::information(this, "提示", "请先在原图中抠取一个区域");
        return;
    }
    
    if (targetView->getImage().isNull()) {
        QMessageBox::information(this, "提示", "请先加载目标图");
        return;
    }
    
    QPoint pastePos = targetView->getPastePosition();
    targetView->setCutoutImage(currentCutout, pastePos);
    cutoutOffset = pastePos;
    
    statusBar()->showMessage("已叠加图像，可拖动调整位置");
}

void MainWindow::onFinishClicked()
{
    if (targetView->getImage().isNull()) {
        QMessageBox::information(this, "提示", "请先加载目标图");
        return;
    }
    
    QString filePath = QFileDialog::getSaveFileName(
        this,
        "保存图像",
        "result.png",
        "PNG图像 (*.png);;JPEG图像 (*.jpg);;BMP图像 (*.bmp)"
    );
    
    if (!filePath.isEmpty()) {
        QImage resultImage = targetView->getImage().copy();
        
        if (targetView->hasCutoutImage()) {
            QPainter painter(&resultImage);
            painter.setRenderHint(QPainter::Antialiasing);
            painter.drawImage(cutoutOffset, targetView->getCutoutImage());
            painter.end();
        }
        
        if (resultImage.save(filePath)) {
            statusBar()->showMessage(QString("图像已保存: %1").arg(filePath));
            QMessageBox::information(this, "成功", QString("图像已保存到:\n%1").arg(filePath));
        } else {
            QMessageBox::critical(this, "错误", "保存图像失败");
        }
    }
}
