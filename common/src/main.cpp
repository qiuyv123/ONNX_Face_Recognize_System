#include "FaceRecoBackend.h"
#include <QDebug> // 加上这个方便调试
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QUrl>

#include "spdlog/sinks/rotating_file_sink.h"
#include "spdlog/sinks/stdout_color_sinks.h"
#include "spdlog/spdlog.h"

void init_log() {
  try {
    // 1. 创建控制台接收器（在屏幕上显示，自动带颜色）
    auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
    console_sink->set_level(
        spdlog::level::info); // 屏幕上只显示 info 以上的信息

    // 2. 创建文件接收器（自动循环覆盖）
    // "logs/robot.log" 是文件名
    // 5 * 1024 * 1024 代表 5MB，超过 5MB 就自动改名备份
    // 3 代表保留最近 3 个备份文件
    auto file_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
        "logs/robot.log", 5 * 1024 * 1024, 3);
    file_sink->set_level(
        spdlog::level::trace); // 文件里记录所有细节，包括 trace

    // 3. 把两个接收器合并到一个 logger 里
    spdlog::sinks_init_list sink_list = {console_sink, file_sink};
    auto logger = std::make_shared<spdlog::logger>("multi_sink", sink_list);

    // 4. 设置为默认 logger，以后直接用 spdlog::info 就会同时输出到这两个地方
    spdlog::set_default_logger(logger);

    // 设置默认格式：[时间] [类型] 内容
    spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] %v");

  } catch (const spdlog::spdlog_ex &ex) {
    printf("日志初始化失败: %s\n", ex.what());
  }
}

int main(int argc, char *argv[]) {
  // 如果你用了 Widgets 模块（比如用了 Charts 或旧式控件），这里要改用
  // QApplication
  QGuiApplication app(argc, argv);

  auto *liveImageProvider = new LiveImageProvider();

  // 2. 实例化 Backend，并把 Provider 传进去
  FaceRecoBackend backend(liveImageProvider);
  QQmlApplicationEngine engine;
  engine.addImageProvider("live", liveImageProvider);
  engine.rootContext()->setContextProperty("backend", &backend);
  // ⚠️ 核心关键点：QML 路径
  // 这里的路径是由 CMake 中的配置拼接而成的：
  // "qrc" + RESOURCE_PREFIX + URI + 文件相对路径
  // "/qt/qml" + "/Face_reco" + "/common/qml/Main.qml"
  const QUrl url(u"qrc:/qt/qml/Face_reco/common/qml/Main.qml"_qs);

  // 连接加载信号，加载失败直接报错并在控制台打印
  QObject::connect(
      &engine, &QQmlApplicationEngine::objectCreated, &app,
      [url](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl) {
          qCritical() << "❌ 致命错误: QML 加载失败，程序即将退出！";
          QCoreApplication::exit(-1);
        } else {
          qDebug() << "✅ QML 加载成功！";
        }
      },
      Qt::QueuedConnection);

  engine.load(url);

  return app.exec();
}