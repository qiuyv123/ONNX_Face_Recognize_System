#pragma once
#include "FaceUploader.h"
#include "Inference.h"
#include "RecordSQLite.h"
#include "VideoStreamCreater.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QImage>              // 解决 "QImage" 相关报错
#include <QObject>             // 解决 "QObject: 未定义基类"
#include <QQuickImageProvider> // 解决 "QQuickImageProvider: 未定义基类"
#include <QSize>
#include <QString>
#include <QStringList>
#include <QMetaObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

// --- 其他标准库 ---
#include <atomic>
#include <chrono>
#include <mutex>
#include <opencv2/opencv.hpp>
#include <thread>

// --- 定义 Image Provider ---
class LiveImageProvider : public QQuickImageProvider {

public:
  LiveImageProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

  // 重写 requestImage：QML 引擎会自动调用这个
  QImage requestImage(const QString &id, QSize *size,
                      const QSize &requestedSize) override {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_currentImage;
  }

  void updateImage(const QImage &image) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_currentImage = image;
  }

private:
  QImage m_currentImage;
  std::mutex m_mutex;
};

// --- 定义 Backend ---
class FaceRecoBackend : public QObject {
  Q_OBJECT
  Q_PROPERTY(int userId READ userId NOTIFY userChanged)
  Q_PROPERTY(QString userName READ userName NOTIFY userChanged)

  Q_PROPERTY(QVariantList cameraList READ cameraList NOTIFY cameraListChanged)
  Q_PROPERTY(QString currentCameraId READ currentCameraId NOTIFY
                 currentCameraIdChanged)

  Q_PROPERTY(QVariantList videoList READ videoList NOTIFY videoListChanged)
  Q_PROPERTY(
      QString currentVideoId READ currentVideoId NOTIFY currentVideoIdChanged)
  Q_PROPERTY(QVariantList historyRecords READ historyRecords NOTIFY
                 historyRecordsChanged)
signals:
  void frameReady(); // 跑推理模型相机信号
  void cameraReady();
  void camerastop();
  void videoframeReady();

  void userChanged();
  void faceRecognized(QString time, QString camId, QString loc, QString name,
                      QString status, QString score);

  void cameraListChanged();
  void currentCameraIdChanged();
  void videoListChanged();
  void currentVideoIdChanged();
  void historyRecordsChanged();
  // 必须加上这个宏，才能使用信号槽
public:
  struct PendingCompareTask {
    std::vector<float> feature;
    QString sourceId;
    QString sourceLocation;
  };

  struct QCamera {

    QCamera(int id, std::string name, std::string location, bool status)
        : _id(id), _name(QString::fromStdString(name)),
          _location(QString::fromStdString(location)), _status(status) {}
    int _id = 0;
    QString _name = "init";
    QString _location = "init";
    bool _status = false;
  };

  explicit FaceRecoBackend(
      LiveImageProvider *provider,
      std::vector<std::unique_ptr<ThreadCapture>> thread_list,
      std::vector<std::shared_ptr<VideoThreadCapture>> video_thread_list,
      QObject *parent = nullptr)
      : QObject(parent), _provider(provider),
        _thread_list(std::move(thread_list)),
        _video_thread_list(std::move(video_thread_list)) {
    ModelRunner::Init();

    // 1. 专门为【相机】打包列表
    for (size_t i = 0; i < _thread_list.size(); ++i) {
      if (_thread_list[i]) {
        QVariantMap map;
        map["id"] = QString::number(_thread_list[i]->_camera.id);
        map["name"] = QString::fromStdString(_thread_list[i]->_camera.name);
        map["location"] = "USB Camera";
        map["active"] = true;
        _cameraList.append(map);
      }
    }
    if (!_cameraList.isEmpty()) {
      _currentCameraId = _cameraList.first().toMap()["id"].toString();
    }

    // 2. 专门为【本地视频】打包列表
    for (size_t i = 0; i < _video_thread_list.size(); ++i) {
      if (_video_thread_list[i]) {
        QVariantMap map;
        map["id"] = QString::number(i); // 直接用数组索引作为 ID
        map["name"] = QString::fromStdString(_video_thread_list[i]->video_name);
        map["location"] = "Local Video";
        map["active"] = true;
        _videoList.append(map);
      }
    }
    if (!_videoList.isEmpty()) {
      _currentVideoId = _videoList.first().toMap()["id"].toString();
    }

    if (!_thread_list.empty() && _thread_list[0]) {
      _cap = _thread_list[0].get();
      spdlog::info("This camera thread name is {}", _cap->_camera.name);
    } else {
      _cap = nullptr;
      spdlog::warn("FaceRecoBackend initialized with empty thread list!");
    }

    if (!_video_thread_list.empty() && _video_thread_list[0]) {
      _video_cap = _video_thread_list[0].get();
      spdlog::info("This Video thread name is {}", _video_cap->video_name);
    } else {
      _video_cap = nullptr;
      spdlog::warn("FaceRecoBackend initialized with empty video thread list!");
    }

	    pushWaitImage();
	    initHistoryStorage();
	    startCompareWorker();
        _compareLoopTimer.setInterval(3000);
        _compareLoopTimer.setSingleShot(false);
        connect(&_compareLoopTimer, &QTimer::timeout, this, [this]() {
          triggerCompareForCurrentMode();
        });
	  }

  ~FaceRecoBackend() override {
    stopAllStreams();
    stopCompareWorker();
    joinWorkerThreads();
    _historyDb.close();
  }

	  void stopAllStreams() {
	    _isRunning = false;
        _compareLoopTimer.stop();
	    resetRecognitionState();

    if (_FacerecoThread.joinable() || _CameraThread.joinable()) {
      if (_cap) {
        _cap->stop();
      }
    }

    if (_VideorecoThread.joinable()) {
      if (_video_cap) {
        _video_cap->stop();
      }
    }
    // 安全回收所有线程
    if (_FacerecoThread.joinable()) {
      _FacerecoThread.join();
    }
    if (_CameraThread.joinable()) {
      _CameraThread.join();
    }
    if (_VideorecoThread.joinable()) {
      _VideorecoThread.join();
    }
  }

  void pushStopImage() {
    QString stopImgPath = resolveResourcePath("common/pictures/Camera_Stop.png");
    QImage stopImg(stopImgPath);
    if (!stopImg.isNull()) {
      stopImg = stopImg.convertToFormat(QImage::Format_RGB888);
      if (_provider) {
        _provider->updateImage(stopImg);
        emit frameReady();
        emit cameraReady();
        emit videoframeReady(); // 统一发一个信号让界面刷新即可
      }
      spdlog::info("已向前端推送 Camera_Stop 占位图");
    } else {
      spdlog::error("占位图片加载失败: {}", stopImgPath.toStdString());
    }
  }

  void pushWaitImage() {
    QString waitImgPath =
        resolveResourcePath("common/pictures/Camera_Wait_Start.png");
    QImage waitImg(waitImgPath);
    if (!waitImg.isNull()) {
      waitImg = waitImg.convertToFormat(QImage::Format_RGB888);
      if (_provider) {
        _provider->updateImage(waitImg);
      }
    } else {
      spdlog::error("鍗犱綅鍥剧墖鍔犺浇澶辫触: {}", waitImgPath.toStdString());
    }
  }

  Q_INVOKABLE void startVideo() {
    const int videoIndex = currentVideoIndex();
    if (videoIndex < 0 || videoIndex >= static_cast<int>(_video_thread_list.size()) ||
        !_video_thread_list[videoIndex]) {
      spdlog::error("视频流列表为空，无法启动！");
      return;
    }

    stopAllStreams();
    joinWorkerThreads();
    resetRecognitionState();

    std::string video_path = _video_thread_list[videoIndex]->_video_road;

    _video_thread_list[videoIndex] =
        std::make_shared<VideoThreadCapture>(video_path);

    // 获取新的干净指针
    _video_cap = _video_thread_list[videoIndex].get();

    // 重新启动
    if (!_video_cap->is_running()) {
      _video_cap->start();
    }
    _isRunning = true;
    _mode = StreamMode::VideoReco;
    _VideorecoThread =
        std::thread(&FaceRecoBackend::Video_Stream_FaceReco, this, _video_cap);
  }

  Q_INVOKABLE void stopVideo() {
    stopAllStreams();
    joinWorkerThreads();
    _mode = StreamMode::Idle;
    pushStopImage();
  }

  Q_INVOKABLE void startnormalCamera() {
    if (!_cap) {
      spdlog::error("相机对象为空，无法启动！");
      return;
    }

    stopAllStreams();
    joinWorkerThreads();
    resetRecognitionState();

    _cap->start();
    _isRunning = true;
    _mode = StreamMode::CameraPreview;
    _CameraThread =
        std::thread(&FaceRecoBackend::Stream_Normalcamera, this, _cap);
  }

  Q_INVOKABLE void stopCamera() {
    stopAllStreams();
    joinWorkerThreads();
    _mode = StreamMode::Idle;
    pushStopImage();
  }

  Q_INVOKABLE void startCamera() {
    if (!_cap) {
      spdlog::error("相机对象为空，无法启动！");
      return;
    }

    stopAllStreams();
    joinWorkerThreads();
    resetRecognitionState();

    _cap->start();
    _isRunning = true;
    _mode = StreamMode::CameraReco;
    _FacerecoThread =
        std::thread(&FaceRecoBackend::Stream_FaceReco, this, _cap);
  }

  Q_INVOKABLE void stopReco() {
    stopAllStreams();
    joinWorkerThreads();
    _mode = StreamMode::Idle;
    pushStopImage();
  }

  Q_INVOKABLE void Uploadface(int userId, QString userName) {
    joinUploadThread();
    _UploadThread =
        std::thread(&FaceRecoBackend::Upload_Face, this, userId, userName);
  }

  Q_INVOKABLE void Compareface() {
    if (_mode != StreamMode::CameraReco && _mode != StreamMode::VideoReco) {
      spdlog::warn("Compare loop can only start in recognition mode");
      return;
    }

    if (!_compareLoopTimer.isActive()) {
      _compareLoopTimer.start();
    }

    triggerCompareForCurrentMode();
  }

  QVariantList cameraList() const { return _cameraList; }
  QString currentCameraId() const { return _currentCameraId; }
  QVariantList videoList() const { return _videoList; }
  QString currentVideoId() const { return _currentVideoId; }
  QVariantList historyRecords() const { return _historyRecords; }

  Q_INVOKABLE void switchMedia(QString id) { switchCamera(id); }

  // 【相机专属】切换逻辑
  Q_INVOKABLE void switchCamera(QString id) {
    if (_currentCameraId == id)
      return;
    const StreamMode previousMode = _mode;
    stopAllStreams();
    joinWorkerThreads();
    pushStopImage();

    _currentCameraId = id;
    emit currentCameraIdChanged();

    int camId = id.toInt();
    for (auto &cap : _thread_list) {
      if (cap && cap->_camera.id == camId) {
        _cap = cap.get();
        spdlog::info("切换到摄像头 ID: {}", camId);
        if (previousMode == StreamMode::CameraReco) {
          startCamera();
        } else if (previousMode == StreamMode::CameraPreview) {
          startnormalCamera();
        } else {
          _mode = StreamMode::Idle;
        }
        return;
      }
    }
  }

  // 【视频专属】切换逻辑
  Q_INVOKABLE void switchVideo(QString id) {
    if (_currentVideoId == id)
      return;
    const StreamMode previousMode = _mode;
    stopAllStreams();
    joinWorkerThreads();
    pushStopImage();

    _currentVideoId = id;
    emit currentVideoIdChanged();

    int vidId = id.toInt();
    if (vidId >= 0 && vidId < _video_thread_list.size()) {
      _video_cap = _video_thread_list[vidId].get();
      if (previousMode == StreamMode::VideoReco) {
        startVideo();
      } else {
        _mode = StreamMode::Idle;
      }
      spdlog::info("切换到本地视频 Index: {}", vidId);
    }
  }

  int userId() const { return _user._id; }
  QString userName() const { return QString::fromStdString(_user._name); }

  void processRecognitionResult(int userId, std::string userName,
                                double confidence,
                                const QString &sourceId = QString(),
                                const QString &sourceLocation = QString());
  void applyCompareResult(Userresult result, const QString &sourceId,
                          const QString &sourceLocation);

  void triggerCompareForCurrentMode();
  void Compare_Face();
  void Upload_Face(int userId, const QString userName);

  void Stream_FaceReco(ThreadCapture *cap);

  void Stream_Normalcamera(ThreadCapture *cap);

  void Video_Stream_FaceReco(VideoThreadCapture *video_cap);

private:
  enum class CompareState {
    Idle,
    NoFace,
    MatchFailed,
    MatchSuccess
  };

  enum class StreamMode {
    Idle,
    CameraPreview,
    CameraReco,
    VideoReco
  };

  static QString resolveResourcePath(const QString &relativePath) {
    QDir appDir(QCoreApplication::applicationDirPath());
    const QStringList candidates = {
        appDir.filePath(relativePath),
        appDir.filePath(QStringLiteral("../") + relativePath),
        appDir.filePath(QStringLiteral("../../") + relativePath)};

    for (const QString &candidate : candidates) {
      if (QFileInfo::exists(candidate)) {
        return QDir::cleanPath(candidate);
      }
    }

    return QDir::cleanPath(appDir.filePath(relativePath));
  }

  int currentVideoIndex() const {
    bool ok = false;
    const int index = _currentVideoId.toInt(&ok);
    return ok ? index : 0;
  }

  void joinUploadThread() {
    if (_UploadThread.joinable()) {
      _UploadThread.join();
    }
  }

  void joinCompareThread() {
    if (_CompareThread.joinable()) {
      _CompareThread.join();
    }
  }

  void joinWorkerThreads() {
    joinUploadThread();
  }

  void startCompareWorker() {
    _compareWorkerRunning = true;
    if (!_CompareThread.joinable()) {
      _CompareThread = std::thread([this]() {
        while (_compareWorkerRunning) {
          PendingCompareTask task;
          if (!_compareTaskQueue.try_pop(task)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
          }

          FaceVector facevector;
          facevector.feature_vector = std::move(task.feature);

          Userresult result;
          {
            std::lock_guard<std::mutex> uploaderLock(_uploaderMutex);
            _uploader.configure("localhost", 8000, "", false);
            result = _uploader.accept_client_result(facevector);
          }

          const bool matched = result._id > 0;
          {
            std::lock_guard<std::mutex> lock(_recognitionStateMutex);
            _compareState = matched ? CompareState::MatchSuccess
                                    : CompareState::MatchFailed;
            _nextCompareAllowedAt = std::chrono::steady_clock::now() +
                                    std::chrono::seconds(3);
          }
          QMetaObject::invokeMethod(
              this,
              [this, result, sourceId = task.sourceId,
               sourceLocation = task.sourceLocation]() mutable {
                applyCompareResult(std::move(result), sourceId, sourceLocation);
              },
              Qt::QueuedConnection);
          _UploadisBusy.store(false);
        }
      });
    }
  }

  void stopCompareWorker() {
    _compareWorkerRunning = false;
    joinCompareThread();
  }

  bool enqueueCompareTask(std::vector<float> feature, const QString &sourceId,
                          const QString &sourceLocation) {
    PendingCompareTask task;
    task.feature = std::move(feature);
    task.sourceId = sourceId;
    task.sourceLocation = sourceLocation;
    if (!_compareTaskQueue.try_push(std::move(task))) {
      _UploadisBusy.store(false);
      return false;
    }
    return true;
  }

  void initHistoryStorage() {
    QString dbPath = resolveResourcePath("logs/recognition_history.db");
    if (!QFileInfo::exists(dbPath)) {
      dbPath = QDir(QCoreApplication::applicationDirPath())
                   .filePath("recognition_history.db");
    }

    if (!_historyDb.init(dbPath.toStdString())) {
      spdlog::error("History database init failed");
      return;
    }

    _historyRecords.clear();
    for (const auto &record : _historyDb.load_records()) {
      _historyRecords.append(toVariantMap(record));
    }
    emit historyRecordsChanged();
  }

  QVariantMap toVariantMap(const RecognitionHistoryRecord &record) const {
    QVariantMap map;
    map["time"] = QString::fromStdString(record.time);
    map["camId"] = QString::fromStdString(record.camera_id);
    map["loc"] = QString::fromStdString(record.location);
    map["name"] = QString::fromStdString(record.user_name);
    map["status"] = QString::fromStdString(record.status);
    map["score"] = QString::fromStdString(record.score);
    return map;
  }

  void appendHistoryRecord(const RecognitionHistoryRecord &record) {
    if (_historyDb.insert_record(record)) {
      _historyRecords.append(toVariantMap(record));
      emit historyRecordsChanged();
    }
  }

  void resetRecognitionState() {
    std::lock_guard<std::mutex> lock(_recognitionStateMutex);
    _compareState = CompareState::Idle;
    _lastDetectedFaces.clear();
    _firstFaceDetectedAt = std::chrono::steady_clock::time_point{};
    _nextCompareAllowedAt = std::chrono::steady_clock::time_point{};
    _user = Userresult();
    emit userChanged();
  }

  void updateFaceState(const std::vector<SCRFD::FaceInfo> &faces) {
    std::lock_guard<std::mutex> lock(_recognitionStateMutex);
    const bool hadFaces = !_lastDetectedFaces.empty();
    _lastDetectedFaces = faces;
    if (faces.empty()) {
      _compareState = CompareState::NoFace;
      _firstFaceDetectedAt = std::chrono::steady_clock::time_point{};
      _nextCompareAllowedAt = std::chrono::steady_clock::time_point{};
    } else if (!hadFaces) {
      _firstFaceDetectedAt = std::chrono::steady_clock::now();
    }
  }

  void drawRecognitionOverlay(cv::Mat &frame) {
    std::vector<SCRFD::FaceInfo> faces;
    CompareState compareState = CompareState::Idle;
    {
      std::lock_guard<std::mutex> lock(_recognitionStateMutex);
      faces = _lastDetectedFaces;
      compareState = _compareState;
    }

    if (faces.empty()) {
      return;
    }

    cv::Scalar color(0, 255, 0);
    if (compareState == CompareState::MatchFailed) {
      color = cv::Scalar(0, 0, 255);
    }

    for (const auto &face : faces) {
      const cv::Rect clipped =
          cv::Rect(face.rect) &
          cv::Rect(0, 0, std::max(frame.cols, 0), std::max(frame.rows, 0));
      if (clipped.width <= 1 || clipped.height <= 1) {
        continue;
      }
      cv::rectangle(frame, clipped, color, 2);
    }
  }

  template <typename CaptureType>
  void tryAutoCompare(CaptureType *cap, const QString &sourceId,
                      const QString &sourceLocation) {
    if (cap == nullptr || _UploadisBusy.load()) {
      return;
    }

    const auto now = std::chrono::steady_clock::now();
    {
      std::lock_guard<std::mutex> lock(_recognitionStateMutex);
      if (_lastDetectedFaces.empty()) {
        return;
      }

      if (_nextCompareAllowedAt != std::chrono::steady_clock::time_point{}) {
        if (now < _nextCompareAllowedAt) {
          return;
        }
      } else {
        if (_firstFaceDetectedAt == std::chrono::steady_clock::time_point{}) {
          _firstFaceDetectedAt = now;
          return;
        }

        if (now - _firstFaceDetectedAt < std::chrono::seconds(1)) {
          return;
        }
      }
    }

    std::vector<float> feature;
    if (!cap->_feature_queue.try_pop(feature)) {
      return;
    }

    bool expected = false;
    if (!_UploadisBusy.compare_exchange_strong(expected, true)) {
      return;
    }
    enqueueCompareTask(std::move(feature), sourceId, sourceLocation);
  }

  QVariantList _cameraList;
  QString _currentCameraId;

  QVariantList _videoList;
  QString _currentVideoId;
  QVariantList _historyRecords;

  bool _isVideoMode = false;

  int _index = 0;

  FaceUploader _uploader;
  std::vector<QCamera> Qcameralist;

  Userresult _user;

  std::atomic<bool> _UploadisBusy{false};

  std::vector<std::unique_ptr<ThreadCapture>> _thread_list;
  std::vector<std::shared_ptr<VideoThreadCapture>> _video_thread_list;

  ThreadCapture *_cap = nullptr;
  VideoThreadCapture *_video_cap = nullptr;

  LiveImageProvider *_provider;
  HistoryDatabaseSQLite _historyDb;

  std::thread _VideorecoThread;

  std::thread _FacerecoThread;
  std::thread _CameraThread;
  std::thread _FeatureThread;
  std::thread _UploadThread;
  std::thread _CompareThread;
  QueueWithLock<PendingCompareTask> _compareTaskQueue{8};

  std::atomic<bool> _isRunning{false};
  std::atomic<bool> _compareWorkerRunning{false};
  StreamMode _mode = StreamMode::Idle;
  CompareState _compareState = CompareState::Idle;
  std::vector<SCRFD::FaceInfo> _lastDetectedFaces;
  std::chrono::steady_clock::time_point _firstFaceDetectedAt{};
  std::chrono::steady_clock::time_point _nextCompareAllowedAt{};
  std::mutex _recognitionStateMutex;
  std::mutex _uploaderMutex;
  QTimer _compareLoopTimer;
};

class FaceRecoParser : public QObject {
  Q_OBJECT
};
