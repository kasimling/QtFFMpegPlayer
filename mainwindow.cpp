#include "mainwindow.h"
#include <QPainter>
#include <QFileDialog>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
: QMainWindow(parent) {
    initializeFFmpeg();

    // Create central widget and main layout
    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    setCentralWidget(centralWidget);

    // Video widget
    videoWidget = new VideoWidget(this);
    videoWidget->setMinimumSize(800, 450);
    videoWidget->setStyleSheet("background-color: #000000;");
    mainLayout->addWidget(videoWidget);

    // Control panel
    QWidget *controlPanel = new QWidget(this);
    controlPanel->setStyleSheet("background-color: #333333; padding: 10px;");
    QHBoxLayout *controlLayout = new QHBoxLayout(controlPanel);

    // Open button
    openButton = new QPushButton(tr("Open"), this);
    openButton->setFixedSize(80, 30);
    openButton->setStyleSheet("QPushButton { background-color: #4CAF50; color: white; border-radius: 4px; }"
    "QPushButton:hover { background-color: #45a049; }");
    controlLayout->addWidget(openButton);

    // Play button
    playButton = new QPushButton(tr("Play"), this);
    playButton->setFixedSize(80, 30);
    playButton->setStyleSheet("QPushButton { background-color: #2196F3; color: white; border-radius: 4px; }"
    "QPushButton:hover { background-color: #0b7dda; }");
    playButton->setEnabled(false);
    controlLayout->addWidget(playButton);

    // Stop button
    stopButton = new QPushButton(tr("Stop"), this);
    stopButton->setFixedSize(80, 30);
    stopButton->setStyleSheet("QPushButton { background-color: #f44336; color: white; border-radius: 4px; }"
    "QPushButton:hover { background-color: #da190b; }");
    stopButton->setEnabled(false);
    controlLayout->addWidget(stopButton);

    // Progress slider
    progressSlider = new QSlider(Qt::Horizontal, this);
    progressSlider->setMinimum(0);
    progressSlider->setMaximum(100);
    progressSlider->setValue(0);
    progressSlider->setStyleSheet("QSlider::groove:horizontal { background-color: #888; height: 4px; }"
    "QSlider::handle:horizontal { background-color: #2196F3; width: 12px; margin: -4px 0; border-radius: 6px; }");
    progressSlider->setEnabled(false);
    controlLayout->addWidget(progressSlider);
    controlLayout->setStretchFactor(progressSlider, 1);

    // Time label
    timeLabel = new QLabel(tr("00:00 / 00:00"), this);
    timeLabel->setStyleSheet("color: white; font-family: Arial; font-size: 12px;");
    timeLabel->setFixedWidth(120);
    controlLayout->addWidget(timeLabel);

    // Volume label
    volumeLabel = new QLabel(tr("🔊"), this);
    volumeLabel->setStyleSheet("color: white; font-family: Arial; font-size: 14px;");
    volumeLabel->setFixedWidth(20);
    controlLayout->addWidget(volumeLabel);

    // Volume slider
    volumeSlider = new QSlider(Qt::Horizontal, this);
    volumeSlider->setMinimum(0);
    volumeSlider->setMaximum(100);
    volumeSlider->setValue(100);
    volumeSlider->setStyleSheet("QSlider::groove:horizontal { background-color: #888; height: 4px; }"
    "QSlider::handle:horizontal { background-color: #2196F3; width: 12px; margin: -4px 0; border-radius: 6px; }");
    volumeSlider->setFixedWidth(100);
    controlLayout->addWidget(volumeSlider);

    // Full screen button
    QPushButton *fullScreenButton = new QPushButton(tr("⤢"), this);
    fullScreenButton->setFixedSize(30, 30);
    fullScreenButton->setStyleSheet("QPushButton { background-color: #666; color: white; border-radius: 4px; font-size: 16px; }"
    "QPushButton:hover { background-color: #888; }");
    controlLayout->addWidget(fullScreenButton);

    mainLayout->addWidget(controlPanel);

    // Set window properties
    setWindowTitle(tr("Qt6 FFmpeg Video Player"));
    resize(1280, 720);

    // Create timer for video display
    displayTimer = new QTimer(this);
    displayTimer->setInterval(40); // ~25 FPS

    // Connect signals and slots
    connect(openButton, &QPushButton::clicked, this, &MainWindow::openFile);
    connect(playButton, &QPushButton::clicked, this, &MainWindow::playPause);
    connect(stopButton, &QPushButton::clicked, this, &MainWindow::stop);
    connect(progressSlider, &QSlider::valueChanged, this, &MainWindow::updateProgress);
    connect(volumeSlider, &QSlider::valueChanged, this, &MainWindow::updateVolume);
    connect(displayTimer, &QTimer::timeout, this, &MainWindow::updateDisplay);
    connect(fullScreenButton, &QPushButton::clicked, this, &MainWindow::toggleFullScreen);
}

MainWindow::~MainWindow() {
    deinitializeFFmpeg();
}

void MainWindow::initializeFFmpeg() {
    //av_register_all();
    avformat_network_init();
}

void MainWindow::deinitializeFFmpeg() {
    // Free FFmpeg resources
    if (rgbBuffer) {
        av_free(rgbBuffer);
        rgbBuffer = nullptr;
    }
    if (rgbFrame) {
        av_frame_free(&rgbFrame);
        rgbFrame = nullptr;
    }
    if (frame) {
        av_frame_free(&frame);
        frame = nullptr;
    }
    if (codecContext) {
        avcodec_free_context(&codecContext);
        codecContext = nullptr;
    }
    if (formatContext) {
        avformat_close_input(&formatContext);
        formatContext = nullptr;
    }
    if (packet) {
        av_packet_free(&packet);
        packet = nullptr;
    }
    if (swsContext) {
        sws_freeContext(swsContext);
        swsContext = nullptr;
    }
}

void MainWindow::openFile() {
    QString fileName = QFileDialog::getOpenFileName(this, tr("Open Video File"), "", tr("Video Files (*.mp4 *.avi *.mkv *.mov *.flv);;All Files (*)"));
    if (fileName.isEmpty()) return;

    // Stop any ongoing playback
    stop();

    // Deinitialize previous FFmpeg resources
    deinitializeFFmpeg();

    // Open video file
    if (!openVideoFile(fileName)) {
        qDebug() << "Failed to open video file";
        return;
    }

    // Enable playback controls
    playButton->setEnabled(true);
    stopButton->setEnabled(true);
    progressSlider->setEnabled(true);

    qDebug() << "Video file opened successfully";
}

bool MainWindow::openVideoFile(const QString &filename) {
    // Open file
    if (avformat_open_input(&formatContext, filename.toUtf8().constData(), nullptr, nullptr) != 0) {
        return false;
    }

    // Retrieve stream information
    if (avformat_find_stream_info(formatContext, nullptr) < 0) {
        avformat_close_input(&formatContext);
        return false;
    }

    // Find video stream
    videoStreamIndex = -1;
    for (unsigned int i = 0; i < formatContext->nb_streams; i++) {
        if (formatContext->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            videoStreamIndex = i;
            break;
        }
    }

    if (videoStreamIndex == -1) {
        avformat_close_input(&formatContext);
        return false;
    }

    // Get codec parameters
    AVCodecParameters *codecParams = formatContext->streams[videoStreamIndex]->codecpar;

    // Find decoder
    codec = avcodec_find_decoder(codecParams->codec_id);
    if (!codec) {
        avformat_close_input(&formatContext);
        return false;
    }

    // Create codec context
    codecContext = avcodec_alloc_context3(codec);
    if (!codecContext) {
        avformat_close_input(&formatContext);
        return false;
    }

    if (avcodec_parameters_to_context(codecContext, codecParams) < 0) {
        avcodec_free_context(&codecContext);
        avformat_close_input(&formatContext);
        return false;
    }

    // Open codec
    if (avcodec_open2(codecContext, codec, nullptr) < 0) {
        avcodec_free_context(&codecContext);
        avformat_close_input(&formatContext);
        return false;
    }

    // Allocate video frame
    frame = av_frame_alloc();
    if (!frame) {
        avcodec_free_context(&codecContext);
        avformat_close_input(&formatContext);
        return false;
    }

    // Allocate RGB frame for conversion
    rgbFrame = av_frame_alloc();
    if (!rgbFrame) {
        av_frame_free(&frame);
        avcodec_free_context(&codecContext);
        avformat_close_input(&formatContext);
        return false;
    }

    // Determine required buffer size
    numBytes = av_image_get_buffer_size(AV_PIX_FMT_RGB24, codecContext->width, codecContext->height, 1);
    rgbBuffer = (uint8_t*)av_malloc(numBytes * sizeof(uint8_t));

    // Assign buffer to RGB frame
    av_image_fill_arrays(rgbFrame->data, rgbFrame->linesize, rgbBuffer, AV_PIX_FMT_RGB24,
                         codecContext->width, codecContext->height, 1);

    // Initialize packet
    packet = av_packet_alloc();
    if (!packet) {
        av_free(rgbBuffer);
        av_frame_free(&rgbFrame);
        av_frame_free(&frame);
        avcodec_free_context(&codecContext);
        avformat_close_input(&formatContext);
        return false;
    }

    // Calculate duration
    duration = formatContext->duration / AV_TIME_BASE * 1000; // in milliseconds

    // Initialize progress slider
    progressSlider->setMaximum(duration);
    timeLabel->setText(tr("00:00 / %1").arg(QTime(0, 0).addMSecs(duration).toString("mm:ss")));

    return true;
}

void MainWindow::playPause() {
    if (!formatContext) return;

    if (!isPlaying) {
        if (isPaused) {
            // Resume playback
            displayTimer->start();
            playButton->setText(tr("Pause"));
            isPlaying = true;
            isPaused = false;
        } else {
            // Start playback
            if (av_seek_frame(formatContext, videoStreamIndex, 0, AVSEEK_FLAG_BACKWARD) < 0) {
                qDebug() << "Seek failed";
                return;
            }
            avcodec_flush_buffers(codecContext);
            displayTimer->start();
            playButton->setText(tr("Pause"));
            isPlaying = true;
            isPaused = false;
        }
    } else {
        // Pause playback
        displayTimer->stop();
        playButton->setText(tr("Play"));
        isPlaying = false;
        isPaused = true;
    }
}

void MainWindow::stop() {
    if (!formatContext) return;

    displayTimer->stop();
    av_seek_frame(formatContext, videoStreamIndex, 0, AVSEEK_FLAG_BACKWARD);
    avcodec_flush_buffers(codecContext);
    playButton->setText(tr("Play"));
    progressSlider->setValue(0);
    timeLabel->setText(tr("00:00 / %1").arg(QTime(0, 0).addMSecs(duration).toString("mm:ss")));
    isPlaying = false;
    isPaused = false;
}

void MainWindow::updateDisplay() {
    if (decodeVideoFrame()) {
        // Convert frame to RGB24
        swsContext = sws_getContext(codecContext->width, codecContext->height,
                                    codecContext->pix_fmt, codecContext->width, codecContext->height,
                                    AV_PIX_FMT_RGB24, SWS_BILINEAR, nullptr, nullptr, nullptr);

        if (swsContext) {
            sws_scale(swsContext, (uint8_t const * const *)frame->data, frame->linesize, 0,
                      codecContext->height, rgbFrame->data, rgbFrame->linesize);

            // Create QImage from RGB data
            QImage image(rgbFrame->data[0], codecContext->width, codecContext->height,
                         rgbFrame->linesize[0], QImage::Format_RGB888);

            videoWidget->setImage(image);

            sws_freeContext(swsContext);
            swsContext = nullptr;
        }

        // Update current position
        if (formatContext) {
            //TODO: Calculate stream currentPosition

            progressSlider->setValue(currentPosition);

            QTime currentTime = QTime(0, 0).addMSecs(currentPosition);
            QTime totalTime = QTime(0, 0).addMSecs(duration);
            timeLabel->setText(tr("%1 / %2").arg(currentTime.toString("mm:ss"))
            .arg(totalTime.toString("mm:ss")));
        }
    } else {
        // End of video
        stop();
    }
}

bool MainWindow::decodeVideoFrame() {
    int ret = av_read_frame(formatContext, packet);
    if (ret < 0) {
        return false; // End of stream or error
    }

    if (packet->stream_index == videoStreamIndex) {
        ret = avcodec_send_packet(codecContext, packet);
        if (ret < 0) {
            av_packet_unref(packet);
            return false;
        }

        ret = avcodec_receive_frame(codecContext, frame);
        if (ret == 0) {
            av_packet_unref(packet);
            return true;
        } else if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
            av_packet_unref(packet);
            return decodeVideoFrame(); // Try again for more data
        } else {
            av_packet_unref(packet);
            return false;
        }
    }

    av_packet_unref(packet);
    return decodeVideoFrame(); // Skip non-video packets
}

void MainWindow::updateProgress(int value) {
    if (!formatContext || !isPlaying) return;

    qint64 timestamp = value / 1000.0; // in seconds
    int64_t seekTarget = timestamp * AV_TIME_BASE;

    if (av_seek_frame(formatContext, videoStreamIndex, seekTarget, AVSEEK_FLAG_BACKWARD) >= 0) {
        avcodec_flush_buffers(codecContext);
        currentPosition = value;
    }
}

void MainWindow::updateVolume(int value) {
    // Volume control (dummy implementation - would connect to audio output)
    qDebug() << "Volume:" << value << "%";
}

void MainWindow::toggleFullScreen() {
    isFullScreen = !isFullScreen;
    if (isFullScreen) {
        showFullScreen();
    } else {
        showNormal();
    }
}

