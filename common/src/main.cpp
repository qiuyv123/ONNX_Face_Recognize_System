#include "Config_Loader.h"
#include "FaceRecoBackend.h"

#include <QDebug>
#include <QDirIterator> // 新增：用于遍历资源
#include <QGuiApplication>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QUrl>
#include <filesystem>

namespace fs = std::filesystem;

#include "spdlog/sinks/rotating_file_sink.h"
#include "spdlog/sinks/stdout_color_sinks.h"
#include "spdlog/spdlog.h"

void init_log() {
  try {
    auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
    console_sink->set_level(spdlog::level::info);

    auto file_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
        "logs/robot.log", 5 * 1024 * 1024, 3);
    file_sink->set_level(spdlog::level::trace);

    spdlog::sinks_init_list sink_list = {console_sink, file_sink};
    auto logger = std::make_shared<spdlog::logger>("multi_sink", sink_list);

    spdlog::set_default_logger(logger);
    spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] %v");

  } catch (const spdlog::spdlog_ex &ex) {
    printf("日志初始化失败: %s\n", ex.what());
  }
}

// 辅助函数：打印所有资源路径，帮你找文件在哪
void printAllResources() {
  qDebug() << "=== 正在扫描 qrc 资源系统 ===";
  QDirIterator it(":", QDirIterator::Subdirectories);
  while (it.hasNext()) {
    qDebug() << "Found resource:" << it.next();
  }
  qDebug() << "===========================";
}

int main(int argc, char *argv[]) {

  fs::path current_path = fs::current_path();

  fs::path config_path = current_path / "config" / "config.yaml";

  // 如果用了 Quick Controls，设置 Style，防止默认为空
  qputenv("QT_QUICK_CONTROLS_STYLE", "Basic");

  QGuiApplication app(argc, argv);

  init_log();
  spdlog::info("程序启动...");

  // 1. 初始化后端 (加 try-catch 防止 yaml 读取崩溃)
  FaceRecoBackend *backend = nullptr;
  LiveImageProvider *liveImageProvider = new LiveImageProvider();

  try {
    std::vector<Camera> camera_list;
    Camera test_camera(1, "philips", "local", "left_below", true);

    std::string video_road = "D:/A_Qtprogram/Face_reco/test/Video";
    camera_list.emplace_back(test_camera);

    std::vector<std::unique_ptr<ThreadCapture>> thread_list =
        VideoStreamCreater::capture_create(camera_list);

    std::vector<std::shared_ptr<VideoThreadCapture>> video_thread_list =
        VideoStreamCreater::video_capture_create(video_road);

    backend = new FaceRecoBackend(liveImageProvider, std::move(thread_list),
                                  std::move(video_thread_list));

  } catch (const std::exception &e) {
    qCritical() << "❌ 初始化崩溃: " << e.what();
    spdlog::error("Init failed: {}", e.what());
    // 不要直接退出，先让界面跑起来看看（或者在这里 return -1）
  }

  QQmlApplicationEngine engine;

  // 2. 注册 Context
  engine.addImageProvider("live", liveImageProvider);
  if (backend) {
    engine.rootContext()->setContextProperty("backend", backend);
  } else {
    // 如果后端挂了，注册一个空对象防止 QML 报错
    qWarning() << "⚠️ 后端初始化失败，使用空对象";
    engine.rootContext()->setContextProperty("backend", (QObject *)nullptr);
  }

  // --- 关键修改：使用 loadFromModule ---
  // 你的 CMake 里 URI 是 Face_reco，文件是 Main.qml
  // 这种加载方式最稳，Qt 会自己找路径
  engine.loadFromModule("Face_reco", "Main");

  // --- 备用方案：如果 loadFromModule 还是不行，启用下面的代码 ---
  /*
  const QUrl url(u"qrc:/qt/qml/Face_reco/common/qml/Main.qml"_qs);
  QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                   &app, [url](QObject *obj, const QUrl &objUrl) {
      if (!obj && url == objUrl) {
          qCritical() << "❌ QML 加载失败！尝试打印所有可用资源路径...";
          printAllResources(); // <--- 打印路径，帮你找原因
          QCoreApplication::exit(-1);
      }
  }, Qt::QueuedConnection);
  engine.load(url);
  */

  return app.exec();
}