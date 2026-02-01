#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QFileDialog>
#include <QTimer>
#include <QImage>
#include <QPixmap>
#include <QResizeEvent>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>
#include <QPainter>
#include <iostream>
extern "C" {
    #include <libavcodec/avcodec.h>
    #include <libavformat/avformat.h>
    #include <libswscale/swscale.h>
    #include <libavutil/imgutils.h>
}

class VideoWidget : public QWidget {
    Q_OBJECT
public:
    explicit VideoWidget(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumSize(400, 300);
        image = QImage();
    }

    void setImage(const QImage &img) {
        image = img;
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override {
        QWidget::paintEvent(event);
        if (!image.isNull()) {
            QPainter painter(this);
            QImage scaledImage = image.scaled(width(), height(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
            int x = (width() - scaledImage.width()) / 2;
            int y = (height() - scaledImage.height()) / 2;
            painter.drawImage(x, y, scaledImage);
        }
    }

private:
    QImage image;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

public slots:
    void openFile();
    void playPause();
    void stop();
    void updateProgress(int value);
    void updateDisplay();
    void updateVolume(int value);
    void toggleFullScreen();

private:
    void initializeFFmpeg();
    void deinitializeFFmpeg();
    bool openVideoFile(const QString &filename);
    bool decodeVideoFrame();

    // FFmpeg variables
    AVFormatContext *formatContext = nullptr;
    AVCodecContext *codecContext = nullptr;
    const AVCodec *codec = nullptr;
    int videoStreamIndex = -1;
    AVFrame *frame = nullptr;
    AVFrame *rgbFrame = nullptr;
    AVPacket *packet = nullptr;
    struct SwsContext *swsContext = nullptr;
    uint8_t *rgbBuffer = nullptr;
    int numBytes = 0;

    // UI elements
    VideoWidget *videoWidget;
    QPushButton *openButton;
    QPushButton *playButton;
    QPushButton *stopButton;
    QSlider *progressSlider;
    QSlider *volumeSlider;
    QLabel *timeLabel;
    QLabel *volumeLabel;

    // Video state
    bool isPlaying = false;
    bool isPaused = false;
    bool isFullScreen = false;
    qint64 duration = 0;
    qint64 currentPosition = 0;
    QTimer *displayTimer;
};

#endif // MAINWINDOW_H
