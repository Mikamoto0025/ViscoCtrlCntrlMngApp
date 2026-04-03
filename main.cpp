#include "mainwindow.h"

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QtVirtualKeyboard>
#include <QByteArray>
#include <QProcessEnvironment>
#include <QScreen>

void myMessageOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    // 出力先ファイルのパスを指定
    QFile outFile("debug_log.txt");
    // Appendモードで開き、書き込みがバッファリングされないように設定
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        return;
    }

    QTextStream out(&outFile);
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");

    // メッセージの種類（Debug, Warning等）を判別
    QString typeStr;
    switch (type) {
    case QtDebugMsg:    typeStr = "Debug";    break;
    case QtInfoMsg:     typeStr = "Info";     break;
    case QtWarningMsg:  typeStr = "Warning";  break;
    case QtCriticalMsg: typeStr = "Critical"; break;
    case QtFatalMsg:    typeStr = "Fatal";    break;
    }

    // ログのフォーマットを整えて書き込み
    out << QString("[%1] %2: %3").arg(timestamp, typeStr, msg) << Qt::endl;
}


int main(int argc, char *argv[])
{
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();

    // Qtに仮想キーボードの使用を指示
    env.insert("QT_IM_MODULE", "qtvirtualkeyboard");
    // qputenv で環境変数を設定 (QProcessEnvironment::setSystemEnvironmentの代替)
    qputenv("QT_IM_MODULE", "qtvirtualkeyboard");
    QApplication a(argc, argv);
    // ハンドラを登録
    qInstallMessageHandler(myMessageOutput);
    QApplication::setStyle("Fusion");
    MainWindow w;
    w.setWindowFlags(Qt::FramelessWindowHint);
    const auto screens = QGuiApplication::screens();

    // セカンドディスプレイがあるか？
#if 1
    if (screens.size() >= 2) {
        QScreen *secondScreen = screens.at(1);

        // セカンド画面の左上に移動
        QRect geom = secondScreen->geometry();
        w.move(geom.topLeft());

        // フルスクリーンにしたい場合
        // w->setGeometry(geom);
        // w->showFullScreen();
    }
#endif
    w.show();
    return a.exec();
}

