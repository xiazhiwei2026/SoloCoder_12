#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QComboBox>
#include <QPushButton>
#include <QHBoxLayout>
#include <QSplitter>
#include "imageview.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onCutoutModeChanged(int index);
    void onCutoutClicked();
    void onPasteClicked();
    void onFinishClicked();
    void onLoadSourceImage();
    void onLoadTargetImage();

private:
    void setupUI();
    void setupConnections();
    
    QWidget *centralWidget;
    QHBoxLayout *mainLayout;
    QSplitter *splitter;
    
    ImageView *sourceView;
    ImageView *targetView;
    
    QComboBox *cutoutModeCombo;
    QPushButton *loadSourceBtn;
    QPushButton *loadTargetBtn;
    QPushButton *finishBtn;
    
    QImage currentCutout;
    QPoint cutoutOffset;
};

#endif // MAINWINDOW_H
