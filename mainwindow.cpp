#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include <QDebug>
#include <QGuiApplication>
#include <QColorDialog>
#include <QtVirtualKeyboard>
#include <QInputMethod>
#include <QQuickWidget>
#include <QSortFilterProxyModel>
#include <QTextStream>
#include <QDateTime>
#include <QMessageLogContext>

// ラベル文字列マップの定義
const std::unordered_map<MainWindow::Page, QString> MainWindow::pageLabelMap = {
    { Page::IDX_ALLMONITOR, "粘コン全体\n監視" },
    { Page::IDX_UNITSET,    "粘コン単体\n設定" },
    { Page::IDX_ALLSET,     "粘コン全体\n一括設定" },
    { Page::IDX_DISTRI,     "振分設定" },
    { Page::IDX_ERR,        "異常詳細" },
    { Page::IDX_SETTING,    "設定全体\n保存・読出" },
    { Page::IDX_SYSTEM,     "システム設定" }
};

// ラベル文字列マップの定義
const std::unordered_map<MainWindow::UnitNo, QString> MainWindow::unitNoLabelMap = {
    { UNIT_NO1,     "1U" },
    { UNIT_NO2,     "2U" },
    { UNIT_NO3,     "3U" },
    { UNIT_NO4,     "4U" },
    { UNIT_NO5,     "5U" },
    { UNIT_NO6,     "6U" },
    { UNIT_NO7,     "7U" },
    { UNIT_NO8,     "8U" },
    { UNIT_NO9,     "9U" },
    { UNIT_NO10,    "10U" }
};

QString stylesheet_radioButtonOn(
    "color: rgb(40, 40, 40);"
    "border-color: rgba(255, 255, 255,0);"
    "image: url(:/images/radiobutton_on.png)"
    );
QString stylesheet_radioButtonOff(
    "color: rgb(40, 40, 40);"
    "border-color: rgba(255, 255, 255,0);"
    "image: url(:/images/radiobutton_off.png)"
    );
QString stylesheet_distriUnitNoLabelOn(
    "color: rgb(40, 40, 40);"
    );
QString stylesheet_distriUnitNoLabelOff(
    "color: rgb(200, 200, 200);"
    );
QString stylesheet_distriUnitNoLabelNoUse(
    "color: rgb(255, 255, 255);"
    );
QString stylesheet_LedOk(
    "border-radius:35px;"
    "background-color:qradialgradient(spread:pad, cx:0.5, cy:0.5, radius:0.5, fx:0.5, fy:0.5, stop:0.0 rgba(0, 255, 0, 255), stop:1 rgba(0, 156, 0, 255));"
    "border-color:rgb(100, 100, 100);"
    );
QString stylesheet_LedNg(
    "border-radius:35px;"
    "background-color:qradialgradient(spread:pad, cx:0.5, cy:0.506, radius:0.5, fx:0.502, fy:0.511, stop:0.0284091 rgba(255, 0, 0, 255), stop:1 rgba(180, 0, 0, 255));"
    "border-color:rgb(100, 100, 100);"
    );
QString stylesheet_LedNone(
    "border-radius:35px;"
    "background-color:qradialgradient(spread:pad, cx:0.5, cy:0.5, radius:0.5, fx:0.5, fy:0.5, stop:0.0 rgba(255, 255, 255, 255), stop:1 rgba(235, 235, 235, 255));"
    "border-color:rgb(100, 100, 100);"
    );
QString stylesheet_BtnActive(
    "border-radius:10px;"
    "background-color:rgb(250, 250, 60);"
    "border:5px outset rgb(160, 160, 40);"
    "color: rgb(40, 40, 40);"
    );
QString stylesheet_BtnNormal(
    "border-radius:10px;"
    "background-color:white;"
    "border:5px outset rgb(140, 140, 140);"
    "color: rgb(40, 40, 40);"
    );
QString stylesheet_BtnDisable(
    "border-radius:10px;"
    "background-color:rgb(180, 180, 180);"
    "border:5px outset rgb(140, 140, 140);"
    "color: rgb(40, 40, 40);"
    );
QString stylesheet_BtnRed(
    "border-radius:10px;"
    "background-color:red;"
    "border:5px outset rgb(220, 0, 0);"
    "color: white;"
    );


//シグナルタワーテスト用
#ifndef DEV_ENV
UINT testSigData = 0;
#endif
/* XBee通信用バッファ */
unsigned char ucTxRfData[256];		//送信データ格納バッファ

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    //外部ファイル読み出し
    loadConfig();

    //シリアル通信初期設定
    // Workerスレッド生成
    workerThread = new QThread(this);
    serialworker = new SerialWorker();
    serialworker->moveToThread(workerThread);
    connect(workerThread, &QThread::finished, serialworker, &QObject::deleteLater);
    connect(serialworker, &SerialWorker::errorOccurred, this, &MainWindow::onSerialErrorOccurred);
    xbee = new XBee();
    connect(xbee, &XBee::rfDataReceived, this, &MainWindow::onRFDataReceived, Qt::QueuedConnection);
    connect(xbee, &XBee::PingNgSignal, this, &MainWindow::PingNgSlot, Qt::QueuedConnection);
    // スレッド開始 & ポートオープン
    workerThread->start();
    QMetaObject::invokeMethod(serialworker, [=]() {
        serialworker->openPort(comPortNum, SERIAL_BAUD_RATE, SERIAL_DATABITS, SERIAL_PARITY, SERIAL_STOPBITS);
    }, Qt::QueuedConnection);
    connect(serialworker, &SerialWorker::receivedData, xbee, &XBee::parseData, Qt::QueuedConnection);

    //仮想キーボード初期設定
    // QQuickWidgetのインスタンスを作成
    QQuickWidget *quickWidget = new QQuickWidget(this);
    // QMLエンジンを初期化するためにダミーのQMLソースを設定
    // プロジェクトのリソースに main.qml ファイルを作成する必要があります
    quickWidget->setSource(QUrl("qrc:/main.qml"));

    // UI 内のすべての QLineEdit にイベントフィルターを設置
    QList<QLineEdit*> edits = this->findChildren<QLineEdit*>();
    for (QLineEdit* edit : edits) {
        edit->installEventFilter(this);
    }

    // 仮想キーボードの表示状態を監視
#if 0
    connect(qApp->inputMethod(), &QInputMethod::visibleChanged, this, [this]() {
        handleKeyboardVisibility(qApp->inputMethod()->isVisible());
        if (!qApp->inputMethod()->isVisible()) {
            // 現在のフォーカスウィジェットを確認
            QWidget *fw = QApplication::focusWidget();
            if (fw && qobject_cast<QLineEdit*>(fw)) {
                fw->clearFocus();  // フォーカス解除
            }
        }
    });
#else

    connect(qApp->inputMethod(), &QInputMethod::visibleChanged, this, [this]() {
        // 【重要】0msでも良いのでTimerを入れることで、イベントループの整理を待ちます
        // iOS/Androidなどでは 100ms 程度待ったほうが確実な場合があります
        QTimer::singleShot(0, this, [this]() {
            bool isVisible = qApp->inputMethod()->isVisible();
            handleKeyboardVisibility(qApp->inputMethod()->isVisible());
            // キーボードが閉じたら、どのLineEditであってもフォーカスを外す
            QWidget *fw = QApplication::focusWidget();
            if (!isVisible) {
                if (fw && qobject_cast<QLineEdit*>(fw)) {
                    fw->clearFocus();
                }
            }
            else {
                //本体設定のパラメータを入力中の場合は、読み出したパラメータに入力値が上書きされるのを防ぐため
                if ((fw->objectName().startsWith("ViscosityUpperLE")) ||
                    (fw->objectName().startsWith("ViscosityLowerLE")) ||
                    (fw->objectName().startsWith("SolventSupplyCountLE")) ||
                    (fw->objectName().startsWith("PulsationCountLE")) ||
                    (fw->objectName().startsWith("SplyShrtgMntrTimeLE")) ||
                    (fw->objectName().startsWith("SplyOverMntrTimeLE")) ||
                    (fw->objectName().startsWith("SolventSplyOverCntLE")) ||
                    (fw->objectName().startsWith("SolventSupplyTimeLE"))
                    ) {
                    ovrwrtDevicePreventFlag = true;
                }
                //本体設定のパラメータを入力中の場合は、読み出したパラメータに入力値が上書きされるのを防ぐため
                else if (fw->objectName().startsWith("Graph")) {
                    ovrwrtGraphPreventFlag = true;
                }
            }
        });
    });
#endif

    readAllParaTimer = new QTimer(this);
    connect(readAllParaTimer, &QTimer::timeout, this, &MainWindow::readAllParameterTimeout);
    waitReadParaResTimer = new QTimer(this);
    connect(waitReadParaResTimer, &QTimer::timeout, this, &MainWindow::waitReadParaResTimeout);
    waitWriteResTimer = new QTimer(this);
    connect(waitWriteResTimer, &QTimer::timeout, this, &MainWindow::waitWriteResTimeout);
    waitPingResTimer = new QTimer(this);
    connect(waitPingResTimer, &QTimer::timeout, this, &MainWindow::waitPingResTimeout);
    waitNo1EnaTimer = new QTimer(this);
    connect(waitNo1EnaTimer, &QTimer::timeout, this, &MainWindow::waitNo1EnaTimeout);
    //for Graph Test
    // testTimer = new QTimer(this);
    // connect(testTimer, &QTimer::timeout, this, &MainWindow::testTimeout);

    //オブジェクトリスト構築
    makeObjectList();

    // ボタンにclickedシグナルを接続
    for (int row = 0; row < maxUnitNum; ++row) {
        // 各行にグループを作成（排他制御用）
        QButtonGroup* group = new QButtonGroup(this);
        group->setExclusive(true); // これにより、1つ押すと他が自動でOFFになる
        for (int col = 0; col < DISTRI_COUNT; ++col) {
            QPushButton* btn = distriRadioButtons[row][col];
            btn->setCheckable(true); // 押しっぱなし状態を有効にする
            group->addButton(btn, col); // IDとして列番号(0,1,2)を登録
            connect(distriRadioButtons[row][col], &QPushButton::clicked, this, &MainWindow::on_DistriButtonClicked);
            //tmp
            if(distriRadioButtons[row][col]->isChecked() == true) {
                distriRadioButtons[row][col]->setStyleSheet(stylesheet_radioButtonOn);
            }
        }
    }

    //パラメータ初期値読み出し
    loadInitParameter();

    //未使用ユニットを非表示
    disableUnitNo();

    //初期表示
    setScreenPage(Page::IDX_ALLMONITOR);
    setSystemSubPage(SystemSubPage::PAGE_TOP);
    initSettingSaveTableView();

    loadBackupInfo();

    initGraphSetting();

    qDebug() << "mainwindow 7";

    //粘コン本体パラメータ読み出し開始
    if(baseUnitNo == BASE_NO1) startReadAllParameter();
    else {
        //親機No1が起動しているか確認
        waitNo1EnaTimer->start(TIME_WAIT_NO1ENA);
        //親機から振分設定情報を受信するまでは全体画面のユニットは何も表示しない
        hideAllUnit();
    }
    //アプリバージョン表示
    ui->appVerLabel->setText(APP_VER);
    backupGraphSetting(selectdUnit);

    ovrwrtGraphPreventFlag = false;
    ovrwrtDevicePreventFlag = false;
    ovrwrtSystemPreventFlag = false;

    //念のため消灯する
    CmOutputUP(0x0000);

    qDebug() << "mainwindow end";
}

MainWindow::~MainWindow()
{
    serialworker->closePort();
    workerThread->quit();
    workerThread->wait();

    delete ui;
}

void MainWindow::setScreenPage(Page idx)
{
    // ラベルの更新（マップから取得）
    auto it = pageLabelMap.find(idx);
    if (it != pageLabelMap.end()) {
        ui->ScreenNameLabel->setText(it->second);
    } else {
        ui->ScreenNameLabel->setText("");
    }
    ui->stackedWidget->setCurrentIndex(static_cast<int>(idx));
}

void MainWindow::setUnitSettingScreen(UnitNo unitNo)
{
    qDebug() << "setUnitSettingScreen" << unitNo;
    qDebug() << "setUnitSettingScreen" << selectdUnit << graphSettingUnitList[selectdUnit][GRAPH_XRANGE]->text();

    // ラベルの更新（マップから取得）
    auto it = unitNoLabelMap.find(unitNo);
    if (it != unitNoLabelMap.end()) {
        ui->UnitNoLabel_Selected_Unit->setText(it->second);
    } else {
        ui->UnitNoLabel_Selected_Unit->setText("");
    }
    selectdUnit = unitNo;
    //当該ユニットの情報を反映
    ui->PvValueLabel_Selected_Unit->setText(pvValueLabelList[unitNo]->text());
    ui->SpValueLabel_Selected_Unit->setText(spValueLabelList[unitNo]->text());
    ui->stackedWidget_ViscoCalib->setCurrentIndex(unitNo);
    ui->stackedWidget_Lamp->setCurrentIndex(unitNo);
    ui->stackedWidget_PulseRate->setCurrentIndex(unitNo);
    ui->stackedWidget_GraphSetting->setCurrentIndex(unitNo);
    ui->stackedWidget_SolventSupply->setCurrentIndex(unitNo);
    ui->stackedWidget_MonitrSettingCB->setCurrentIndex(unitNo);
    ui->stackedWidget_MonitrSettingLE->setCurrentIndex(unitNo);
    ui->OverallMonitoringBtn->setChecked(false);

    //現在の状態を保持
    backupGraphSetting(unitNo);
    backupDeviceSetting(unitNo);

    graphPlots_Selected->graph(0)->data().data()->clear();
    // updateGraphRangeUnitSetting();
    // updateGraphMonitorringLineUnitSetting();
    updateGraphSpLineUnitSetting();

    ui->stackedWidget->widget((int)Page::IDX_UNITSET)->setStyleSheet(
                "background-color: rgb(255, 255, 255);"
                "border: 2px solid rgb(80, 80, 80);"
                );
    ui->stackedWidget->widget((int)Page::IDX_UNITSET)->setEnabled(true);

    setGraphData(unitNo, ui->PvValueLabel_Selected_Unit->text().toDouble(), ui->SpValueLabel_Selected_Unit->text().toDouble());

    setScreenPage(Page::IDX_UNITSET);
}

void MainWindow::setSystemSubPage(SystemSubPage idx)
{
    if((idx == SystemSubPage::PAGE_TOP) || (idx == SystemSubPage::PAGE_RESET)) ui->stackedWidget_System_Main->setCurrentIndex(0);
    else ui->stackedWidget_System_Main->setCurrentIndex(1);
    ui->stackedWidget_System_Sub->setCurrentIndex(static_cast<int>(idx));
}

void MainWindow::reflectColorToUnitNoButton(QLabel *label, const QString& labelStyleSheet)
{
    int index = printColorLabelList.indexOf(label);
    // qDebug() << "reflectColorToUnitNoButton" << label->objectName() << labelStyleSheet;

    if (index >= 0 && index < unitNoButtonList.size()) {
        QPushButton* btn = unitNoButtonList[index];
        QString bgStyle = "border-radius:10px;";
        QColor  borderColor(60, 60, 60); // fallback

        // --- 単色背景の場合 ---
        QRegularExpression reColor(R"(background-color:\s*#([0-9a-fA-F]{6}))");
        auto m = reColor.match(labelStyleSheet);
        if (m.hasMatch()) {
            QColor bg("#" + m.captured(1));
            borderColor = darkerColor(bg);
            bgStyle += QString("background-color:%1;").arg(bg.name());
            QColor text = autoTextColor(bg);
            bgStyle += QString("color:%1;").arg(text.name());
        }
        else {
            // --- グラデーション（金銀） ---
            QRegularExpression reGrad(R"(background-color:\s*qlineargradient\([^)]*\))");
            auto mg = reGrad.match(labelStyleSheet);
            if (mg.hasMatch()) {
                bgStyle += mg.captured(0) + ";";
                // 金銀グラデーション用（固定色）
                bgStyle += "color:#333333;";
                if (isGoldStyle(labelStyleSheet)) {
                    borderColor = QColor(160, 120, 30);
                }
                else if (isSilverStyle(labelStyleSheet)) {
                    borderColor = QColor(110, 110, 120);
                }
            }
         }

        QString baseStyle =
            bgStyle +
            QString("border:5px outset %1;").arg(borderColor.name());

        btn->setStyleSheet(baseStyle);
    }
}

void MainWindow::applySettingToUI(const QJsonObject &root)
{
    bool result = true;
    QByteArray distr;
    // ============================================================
    // 1. header の反映
    // ============================================================
    QJsonObject header = root["header"].toObject();

    QString productName    = header["productName"].toString();
    QString saveDate       = header["saveDate"].toString();
    int     printingNumber = header["printingNumber"].toInt();
    QVector<UnitConfig> unitInfo;

    // ============================================================
    // 2. units の反映（ユニット数に応じて存在分だけ処理）
    // ============================================================
    QJsonArray units = root["units"].toArray();
    //読み出した情報をUIに反映
    unitInfo.resize(printingNumber);
    for(int i = 0; i < printingNumber; ++i) {
        QJsonObject unit = units[i].toObject();
        int unitNo = unit[BACKUP_ITEM_UNITNO].toInt();
        distr.append(unitNo + 1);
        unitInfo[i].unitNo = unitNo;
        unitInfo[i].sp = unit[BACKUP_ITEM_SP].toString();
        unitInfo[i].graphY = unit[BACKUP_ITEM_GRAPHY].toString();
        unitInfo[i].graphX = unit[BACKUP_ITEM_GRAPHX].toString();
        unitInfo[i].slvSplyTimeLE = unit[BACKUP_ITEM_SLVSPLYTIME].toString();
        unitInfo[i].viscoCB = unit[BACKUP_ITEM_VISCCB].toBool();
        qDebug() << "applySettingToUI       $$$$$$$$$$$$     VISCOSITY_CB" << unitNo << i << unitInfo[i].viscoCB;
        unitInfo[i].slvRflCB = unit[BACKUP_ITEM_SLVRFLCB].toBool();
        unitInfo[i].inkRflCB = unit[BACKUP_ITEM_INKRFLCB].toBool();
        unitInfo[i].slvSplyShrtCB = unit[BACKUP_ITEM_SLVSHRTGCB].toBool();
        unitInfo[i].slvSplyOverCB = unit[BACKUP_ITEM_SLVOVERCB].toBool();
        unitInfo[i].viscUpperLE = unit[BACKUP_ITEM_VISCUPPER].toString();
        unitInfo[i].viscLowerLE = unit[BACKUP_ITEM_VISCLOWER].toString();
        unitInfo[i].slvRflCntLE = unit[BACKUP_ITEM_SLVRFLCNT].toString();
        unitInfo[i].inkRflCntLE = unit[BACKUP_ITEM_INKRFLCNT].toString();
        unitInfo[i].slvShrtTimeLE = unit[BACKUP_ITEM_SLVSHRTTIME].toString();
        unitInfo[i].slvOverTimeLE = unit[BACKUP_ITEM_SLVOVERTIME].toString();
        unitInfo[i].slvSplyCntLE = unit[BACKUP_ITEM_SLVSPLYCNT].toString();
    }

    //現在の振分設定と読み出した振分設定を比較
    if(sendAllUnitAdrress.size() == printingNumber) {
        for(int i = 0; i < printingNumber; ++i) {
            if(sendAllUnitAdrress[i].unitNo != unitInfo[i].unitNo) {
                result = false;
                break;
            }
        }
    }
    else result = false;

    if(result == false) {
        qDebug() << "showDistrDialog" << distr;
        showDistrDialog(distr);
    }
    else {
        setEnableAllWriteBtn(false);
        //グラフ、本体設定に反映
        for(int i = 0; i < printingNumber; ++i) {
            int unitNo = unitInfo[i].unitNo;
            selectdUnit = unitNo;
            //グラフ設定
            graphSettingUnitList[unitNo][GRAPH_YRANGE]->setText(unitInfo[i].graphY);
            graphSettingUnitList[unitNo][GRAPH_XRANGE]->setText(unitInfo[i].graphX);
            determineGraphUnitSetting();
            //本体設定
            spValueLabelList[unitNo]->setText(unitInfo[i].sp);
            solventSupplyUnitList[unitNo]->setText(unitInfo[i].slvSplyTimeLE);
            monitorSettingCBUnitList[unitNo][VISCOSITY_CB]->setChecked(unitInfo[i].viscoCB);
            qDebug() << "applySettingToUI    #########     VISCOSITY_CB" << unitNo << i << monitorSettingCBUnitList[unitNo][VISCOSITY_CB]->isChecked();
            monitorSettingCBUnitList[unitNo][SOLVENT_REFILL_CB]->setChecked(unitInfo[i].slvRflCB);
            monitorSettingCBUnitList[unitNo][INK_REFILL_CB]->setChecked(unitInfo[i].inkRflCB);
            monitorSettingCBUnitList[unitNo][SOLVENT_SPLYSHRTG_CB]->setChecked(unitInfo[i].slvSplyShrtCB);
            monitorSettingCBUnitList[unitNo][SOLVENT_SPLYOVER_CB]->setChecked(unitInfo[i].slvSplyOverCB);
            monitorSettingLEUnitList[unitNo][VISCOSITY_UPPER_LE]->setText(unitInfo[i].viscUpperLE);
            monitorSettingLEUnitList[unitNo][VISCOSITY_LOWER_LE]->setText(unitInfo[i].viscLowerLE);
            monitorSettingLEUnitList[unitNo][SOLVENT_REFILL_LE]->setText(unitInfo[i].slvRflCntLE);
            monitorSettingLEUnitList[unitNo][INK_REFILL_LE]->setText(unitInfo[i].inkRflCntLE);
            monitorSettingLEUnitList[unitNo][SOLVENT_SPLYSHRTG_LE]->setText(unitInfo[i].slvShrtTimeLE);
            monitorSettingLEUnitList[unitNo][SOLVENT_SPLYOVER_LE]->setText(unitInfo[i].slvOverTimeLE);
            monitorSettingLEUnitList[unitNo][SOLVENT_SPLYOVER_REFILL_LE]->setText(unitInfo[i].slvSplyCntLE);
            determineDeviceUnitSetting(true);
        }
        //読み出した設定ファイルが書き込み完了したか判断するため
        fileApplyCount = printingNumber;
        //読み出した設定に対して、後から上書きしやすいように保存名にセットする
        ui->productNameInputLE->setText(productName);
    }
}

void MainWindow::applyMonitorLamp(int unitNo)
{
    bool result = true;
    if(ovrwrtDevicePreventFlag == false) {
        //粘度監視
        if(monitorSettingCBUnitList[unitNo][VISCOSITY_CB]->isChecked() == true) {
            if(allPara[unitNo][PARA_ADRS_MNTR_PV] == 0) {
                viscoMntrLampList[unitNo]->setStyleSheet(stylesheet_LedOk);
            }
            else {
                viscoMntrLampList[unitNo]->setStyleSheet(stylesheet_LedNg);
                result = false;
            }
        }
        else {
            viscoMntrLampList[unitNo]->setStyleSheet(stylesheet_LedNone);
        }
        //溶剤補充監視
        if(monitorSettingCBUnitList[unitNo][SOLVENT_REFILL_CB]->isChecked() == true) {
            if(allPara[unitNo][PARA_ADRS_MNTR_SLVRFLL] == 0) {
                solveRefillMntrLampList[unitNo]->setStyleSheet(stylesheet_LedOk);
                RefillSolventButtonList[unitNo]->setStyleSheet(stylesheet_BtnNormal);
            }
            else {
                solveRefillMntrLampList[unitNo]->setStyleSheet(stylesheet_LedNg);
                RefillSolventButtonList[unitNo]->setStyleSheet(stylesheet_BtnRed);
                result = false;
            }
        }
        else {
            solveRefillMntrLampList[unitNo]->setStyleSheet(stylesheet_LedNone);
        }
        //インキ補充監視
        if(monitorSettingCBUnitList[unitNo][INK_REFILL_CB]->isChecked() == true) {
            if(allPara[unitNo][PARA_ADRS_MNTR_INKRFLL] == 0) {
                inkRefillMntrLampList[unitNo]->setStyleSheet(stylesheet_LedOk);
                RefillInkButtonList[unitNo]->setStyleSheet(stylesheet_BtnNormal);
            }
            else {
                inkRefillMntrLampList[unitNo]->setStyleSheet(stylesheet_LedNg);
                RefillInkButtonList[unitNo]->setStyleSheet(stylesheet_BtnRed);
                result = false;
            }
        }
        else {
            inkRefillMntrLampList[unitNo]->setStyleSheet(stylesheet_LedNone);
        }
        //溶剤供給不足監視
        if(monitorSettingCBUnitList[unitNo][SOLVENT_SPLYSHRTG_CB]->isChecked() == true) {
            if(allPara[unitNo][PARA_ADRS_MNTR_SLVSHRT] == 0) {
                solveSplyShortMntrLampList[unitNo]->setStyleSheet(stylesheet_LedOk);
            }
            else {
                solveSplyShortMntrLampList[unitNo]->setStyleSheet(stylesheet_LedNg);
                result = false;
            }
        }
        else {
            solveSplyShortMntrLampList[unitNo]->setStyleSheet(stylesheet_LedNone);
        }
        //溶剤過剰供給監視
        if(monitorSettingCBUnitList[unitNo][SOLVENT_SPLYOVER_CB]->isChecked() == true) {
            if(allPara[unitNo][PARA_ADRS_MNTR_SLVOVER] == 0) {
                solveSplyOverMntrLampList[unitNo]->setStyleSheet(stylesheet_LedOk);
            }
            else {
                solveSplyOverMntrLampList[unitNo]->setStyleSheet(stylesheet_LedNg);
                result = false;
            }
        }
        else {
            solveSplyOverMntrLampList[unitNo]->setStyleSheet(stylesheet_LedNone);
        }
    }
    //通信監視
    commMntrLampList[unitNo]->setStyleSheet(stylesheet_LedOk);
    unitGroupBox[unitNo][0]->setEnabled(true);
    unitGroupBox[unitNo][0]->setStyleSheet(
        "background-color: rgba(255, 255, 255, 0);"
        "border-color: rgba(255, 255, 255,0);"
        );
    if(result == true) {
        monitorLampUnitList[unitNo][ERR_LAMP]->setStyleSheet(stylesheet_LedNone);
        errLampLabelList[unitNo]->setStyleSheet(stylesheet_LedNone);
        errUnit[unitNo] = false;
    }
    else {
        monitorLampUnitList[unitNo][ERR_LAMP]->setStyleSheet(stylesheet_LedNg);
        errLampLabelList[unitNo]->setStyleSheet(stylesheet_LedNg);
        errUnit[unitNo] = true;
    }
    //異常有無を表示灯に反映する
    applyIndicatorLight();
}

void MainWindow::sendStopUnitCmd()
{
    qDebug() <<"sendStopUnitCmd unitNo: " << selectdUnit;
    CmdType type;
    unsigned long long sendAddress;
    QByteArray tmp;
    if(baseUnitNo == BASE_NO1) {
        sendAddress = unitAdrress[selectdUnit];
        tmp = viscoctrl->getCmdPumpStop(BASE_NO1);
        type = UnitWrite;
    }
    else {
        //親機No1に送信する
        sendAddress = baseAdrress[BASE_NO1];
        //親機No2からNo1を経由して子機に設定する場合はFVCに子機Noを設定
        tmp = viscoctrl->getCmdPumpStop(selectdUnit + 1);
        type = WriteGW;
    }

    int frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, sendAddress,
                                             reinterpret_cast<const unsigned char*>(tmp.constData()),
                                             tmp.size());
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
    qDebug() << "on_StopBtn_Unit_clicked" << sendByteArray.toHex();
#ifndef DEBUG_ON
    trySendSerialData(type, sendByteArray);
#endif
}

void MainWindow::sendStopAllCmd()
{
    QByteArray tmp;
    CmdType type;
    unsigned long long sendAddress;
    sendWriteTargetUnit = 0;
    if(baseUnitNo == BASE_NO1) {
        sendAddress = sendAllUnitAdrress[sendWriteTargetUnit].adrress;
        tmp = viscoctrl->getCmdPumpStop(BASE_NO1);
        type = AllWrite;
    }
    else {
        //親機No1に送信する
        sendAddress = baseAdrress[BASE_NO1];
        tmp = viscoctrl->getCmdPumpStop(sendAllUnitAdrress[sendWriteTargetUnit].unitNo + 1);
        type = AllPumpStopWrite;
    }
    memset(&writeAllCmd, 0, sizeof(writeAllCmd));
    memcpy(&writeAllCmd, tmp.constData(), qMin(static_cast<int>(sizeof(writeAllCmd)), tmp.size()));
    writeAllCmdSize = tmp.size();
    int frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, sendAddress,
                                         reinterpret_cast<const unsigned char*>(tmp.constData()),
                                         tmp.size());
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
    qDebug() << "on_StopBtn__All_clicked" << sendByteArray.toHex();
#ifndef DEBUG_ON
    trySendSerialData(type, sendByteArray);
#endif
    setEnableAllWriteBtn(false);
}

void MainWindow::sendDeviceSettingUnitCmd(bool all)
{
    unsigned long long sendAddress;
    CmdType type;
    QByteArray tmp;
    int unitNo;
    if(baseUnitNo == BASE_NO1) {
        sendAddress = unitAdrress[selectdUnit];
        type = UnitWrite;
        unitNo = selectdUnit;
    }
    else {
        sendAddress = baseAdrress[BASE_NO1];;
        type = WriteGW;
        unitNo = selectdUnit + 1;
    }
    if(all == false) tmp = viscoctrl->getCmdSetUnitSettings(baseUnitNo, unitNo, solventSupplyUnitList,
                                                            monitorSettingCBUnitList, monitorSettingLEUnitList,
                                                            false);
    else  tmp = viscoctrl->getCmdSetUnitSettingsAllInfo(baseUnitNo, unitNo, spValueLabelList[selectdUnit],
                                                        unitParameterList[selectdUnit][PARA_ADRS_PUMPSTOP],
                                                        solventSupplyUnitList, monitorSettingCBUnitList,
                                                        monitorSettingLEUnitList);
    qDebug() << "on_SettingConfirmBtn_Unit_clicked" << tmp.size() << tmp.toHex();


    int frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, sendAddress,
                                             reinterpret_cast<const unsigned char*>(tmp.constData()),
                                             tmp.size());
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
    qDebug() << "on_SettingConfirmBtn_Unit_clicked" << sendByteArray.toHex();
#ifndef DEBUG_ON
    trySendSerialData(type, sendByteArray);
#endif
}

void MainWindow::sendDeviceSettingAllCmd()
{
    QByteArray tmp;
    CmdType type;
    unsigned long long sendAddress;
    int unitNo;
    sendWriteTargetUnit = 0;
    qDebug() << "sendDeviceSettingAllCmd aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa" << sendAllUnitAdrress[sendWriteTargetUnit].unitNo;
    if(baseUnitNo == BASE_NO1) {
        sendAddress = sendAllUnitAdrress[sendWriteTargetUnit].adrress;
        type = AllWrite;
        unitNo = sendAllUnitAdrress[sendWriteTargetUnit].unitNo;
    }
    else {
        //親機No1に送信する
        sendAddress = baseAdrress[BASE_NO1];
        type = AllDeviceWrite;
        unitNo = sendAllUnitAdrress[sendWriteTargetUnit].unitNo + 1;
    }
    tmp = viscoctrl->getCmdSetUnitSettings(baseUnitNo, unitNo, solventSupplyUnitList, monitorSettingCBUnitList, monitorSettingLEUnitList, true);
    memset(&writeAllCmd, 0, sizeof(writeAllCmd));
    memcpy(&writeAllCmd, tmp.constData(), qMin(static_cast<int>(sizeof(writeAllCmd)), tmp.size()));
    writeAllCmdSize = tmp.size();
    int frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, sendAddress,
                                             reinterpret_cast<const unsigned char*>(tmp.constData()),
                                             tmp.size());
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
    qDebug() << "on_SettingConfirmBtn_All_clicked" << sendByteArray.toHex();
#ifndef DEBUG_ON
    trySendSerialData(type, sendByteArray);
#endif
    setEnableAllWriteBtn(false);
}

void MainWindow::clearUnitParaInfo(int unitNo)
{

}

QByteArray MainWindow::sendPing()
{
    unsigned long long sendAdreess;
    QByteArray tmp = viscoctrl->getCmdPing();
    if(baseUnitNo == BASE_NO1) sendAdreess = baseAdrress[BASE_NO2];
    else sendAdreess = baseAdrress[BASE_NO1];
    int frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, sendAdreess,
                                             reinterpret_cast<const unsigned char*>(tmp.constData()),
                                             tmp.size());
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
    qDebug() << "sendPing" << QString::number(sendAdreess, 16) << sendByteArray.size() << sendByteArray.toHex();

    return sendByteArray;
}

void MainWindow::sendRefillMonitorSolventOn(int unit)
{
    qDebug() <<"sendRefillMonitorSolventOn unitNo: " << unit;
    CmdType type;
    unsigned long long sendAddress;
    QByteArray tmp;
    if(baseUnitNo == BASE_NO1) {
        sendAddress = unitAdrress[unit];
        tmp = viscoctrl->getCmdRefillSolvent(BASE_NO1);
        type = UnitWrite;
    }
    else {
        //親機No1に送信する
        sendAddress = baseAdrress[BASE_NO1];
        //親機No2からNo1を経由して子機に設定する場合はFVCに子機Noを設定
        tmp = viscoctrl->getCmdRefillSolvent(unit + 1);
        type = WriteGW;
    }

    int frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, sendAddress,
                                         reinterpret_cast<const unsigned char*>(tmp.constData()),
                                         tmp.size());
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
    qDebug() << "onRefillMonitorSolventOn" << sendByteArray.toHex();
#ifndef DEBUG_ON
    trySendSerialData(type, sendByteArray);
#endif
}

void MainWindow::sendRefillMonitorInkOn(int unit)
{
    qDebug() <<"sendRefillMonitorInkOn: " << unit;
    CmdType type;
    unsigned long long sendAddress;
    QByteArray tmp;
    if(baseUnitNo == BASE_NO1) {
        sendAddress = unitAdrress[unit];
        tmp = viscoctrl->getCmdRefillInk(BASE_NO1);
        type = UnitWrite;
    }
    else {
        //親機No1に送信する
        sendAddress = baseAdrress[BASE_NO1];
        //親機No2からNo1を経由して子機に設定する場合はFVCに子機Noを設定
        tmp = viscoctrl->getCmdRefillInk(unit + 1);
        type = WriteGW;
    }

    int frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, sendAddress,
                                             reinterpret_cast<const unsigned char*>(tmp.constData()),
                                             tmp.size());
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
    qDebug() << "onRefillMonitorInkOn" << sendByteArray.toHex();
#ifndef DEBUG_ON
    trySendSerialData(type, sendByteArray);
#endif
}

void MainWindow::sendResetExe(int unit)
{
    CmdType type;
    unsigned long long sendAddress;
    QByteArray tmp;
    if(baseUnitNo == BASE_NO1) {
        sendAddress = unitAdrress[unit];
        tmp = viscoctrl->getCmdReset(BASE_NO1);
        type = UnitWrite;
    }
    else {
        //親機No1に送信する
        sendAddress = baseAdrress[BASE_NO1];
        //親機No2からNo1を経由して子機に設定する場合はFVCに子機Noを設定
        tmp = viscoctrl->getCmdReset(unit + 1);
        type = WriteGW;
    }

    int frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, sendAddress,
                                             reinterpret_cast<const unsigned char*>(tmp.constData()),
                                             tmp.size());
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
    qDebug() << "sendResetExe:unitNo" << unit << sendByteArray.toHex();
#ifndef DEBUG_ON
    trySendSerialData(type, sendByteArray);
#endif
}

void MainWindow::extendTimer(QTimer *timer, int additionalMs)
{
    if (timer->isActive()) {
        // 残り時間を取得（停止中は -1 が返るため 0 で丸める）
        int currentRemain = std::max(0, timer->remainingTime());
        int time = currentRemain + additionalMs;
        qDebug() << "EEEEEEEEEEEEEE extendTimer :" << timer->objectName() << time;
        timer->start(time);
    }
}

void MainWindow::setEnableAllWriteBtn(bool flag)
{
    QString styleSheet;
    if(flag == true) styleSheet = stylesheet_BtnNormal;
    else styleSheet = stylesheet_BtnDisable;
    ui->ChangeSettingBtn_Selected_All->setEnabled(flag);
    ui->SettingConfirmBtn_All->setEnabled(flag);
    ui->StopBtn__All->setEnabled(flag);
    ui->fileReadBtn->setEnabled(flag);
    ui->ChangeSettingBtn_Selected_All->setStyleSheet(styleSheet);
    ui->SettingConfirmBtn_All->setStyleSheet(styleSheet);
    ui->StopBtn__All->setStyleSheet(styleSheet);
    ui->fileReadBtn->setStyleSheet(styleSheet);
    //無効にすると一括書き込み時に押したボタンから他のラインエディットにフォーカスが移っていしまうため
    ui->stackedWidget->setFocus();
}

void MainWindow::sendUnitEnable(int unitNo, bool ena)
{
    QByteArray tmp = viscoctrl->getCmdUnitEnable(unitNo, ena);
    int frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, baseAdrress[BASE_NO2],
                                             reinterpret_cast<const unsigned char*>(tmp.constData()),
                                             tmp.size());
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
    qDebug() << "sendUnitEnable unit ena" << unitNo << ena;

    QMetaObject::invokeMethod(serialworker, "sendData",
                          Qt::QueuedConnection,
                          Q_ARG(QByteArray, sendByteArray));

}

void MainWindow::changeUnitEnable(int unitNo, bool ena)
{
    qDebug() << "changeUnitEnable CCCCCCCCCCCCCCCC" << unitNo << ena;
    if(ena == false) {
        commMntrLampList[unitNo]->setStyleSheet(stylesheet_LedNg);
        monitorLampUnitList[unitNo][ERR_LAMP]->setStyleSheet(stylesheet_LedNg);
        errLampLabelList[unitNo]->setStyleSheet(stylesheet_LedNg);
        unitGroupBox[unitNo][0]->setEnabled(false);
        unitGroupBox[unitNo][0]->setStyleSheet(
                    "background-color: rgba(120, 120, 120, 100);"
                    "border-color: rgba(255, 255, 255,0);"
                    );
        if(ui->stackedWidget->currentIndex() == (int)Page::IDX_UNITSET) {
            if(selectdUnit == unitNo) {
                ui->stackedWidget->widget((int)Page::IDX_UNITSET)->setStyleSheet(
                            "background-color: rgb(120, 120, 120);"
                            "border: 2px solid rgb(80, 80, 80);"
                            );
                ui->stackedWidget->widget((int)Page::IDX_UNITSET)->setEnabled(false);
            }
        }
        errUnit[unitNo] = true;
    }
    //異常有無を表示灯に反映する
    applyIndicatorLight();
}

void MainWindow::applyIndicatorLight()
{
#ifndef DEV_ENV
    //表示灯：緑点灯
    UINT value;
    value = 0x0001;
    for(int i = 0; i < sendAllUnitAdrress.size(); i++) {
        int u = sendAllUnitAdrress[i].unitNo;
            qDebug() << "Checking Unit:" << u << "Error:" << errUnit[u];
        if(errUnit[u] == true) {
            qDebug() << "Checking Unit:" << u << "Error trueeeeeeee";
            //表示灯：赤点灯
            value = 0x0004;
            break;
        }
    }
    if(errNo1 == true) value = 0x0002;
    qDebug() << "applyIndicatorLight value:" << value;
    CmOutputUP(value);
#endif
}

void MainWindow::sendDistriSetting(QByteArray unitSts)
{
    QByteArray tmp = viscoctrl->getCmdDistriSetting(baseUnitNo, unitSts);
    qDebug() << "getCmdDistriSetting" << tmp.size() << tmp.toHex();
    unsigned long long sendAdreess;
    if(baseUnitNo == BASE_NO1) sendAdreess = baseAdrress[BASE_NO2];
    else sendAdreess = baseAdrress[BASE_NO1];
    int frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, sendAdreess,
                                             reinterpret_cast<const unsigned char*>(tmp.constData()),
                                             tmp.size());
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
    qDebug() << "getCmdDistriSetting" << sendAdreess << sendByteArray.size() << sendByteArray.toHex();

#ifndef DEBUG_ON
    if(baseUnitNo == BASE_NO1) {
        if(baseNo2LostFlag == false) trySendSerialData(OpeDistri, sendByteArray);
    }
    else trySendSerialData(OpeDistri, sendByteArray);
#endif

}

void MainWindow::checkFileApplyCount()
{
    if(fileApplyCount > 0) {
        fileApplyCount--;
        if(fileApplyCount == 0) setEnableAllWriteBtn(true);
    }
}

void MainWindow::hideAllUnit()
{
    for (int row = 0; row < maxUnitNum; ++row) {
        distriUnitNoList[row]->setStyleSheet(stylesheet_distriUnitNoLabelNoUse);
        unitGroupBox[row][0]->hide();
        unitGroupBox[row][1]->hide();
        settingUnitNoButtonList[row]->hide();
    }
}

void MainWindow::dialogReject()
{
    QWidget *widget = QApplication::activeModalWidget();
    if(widget) {
        QDialog *dialog = qobject_cast<QDialog*>(widget);
        if(dialog) dialog->reject();
        else widget->close();
    }
}

void MainWindow::confirmDistriSetting()
{
    qDebug() << "confirmDistriSetting unitSts" << unitSts;
    //設定結果を相手の親機に送信
    sendDistriSetting(unitSts);
    bk_unitSts = unitSts;

    //一括設定時の送信先ユニットアドレスを更新
    if(baseUnitNo == BASE_NO1) sendAllUnitAdrress = baseNo1UnitAdrress;
    else sendAllUnitAdrress = baseNo2UnitAdrress;
    useUnitAdrress = baseNo1UnitAdrress + baseNo2UnitAdrress;

    //パラメータ読み出し中に変更した場合は、最初のユニットから読み出し直す
    if(baseUnitNo == BASE_NO1) {
        if(!waitReadParaResTimer->isActive()) {
            qDebug() << "振分設定 変更 タイマ停止中" << changeDistriFlag << "\n";
            qDebug() << "変更後の送信先アドレス" << changeDistriFlag << "\n";
            //キュー済みのAllReadコマンドは削除する
            dequeueAllReadCmd();
            startReadAllParameter();
        }
        else {
            qDebug() << "振分設定 変更 タイマ起動中\n";
            changeDistriFlag = true;
        }
        qDebug() << "振分設定 変更したときの読み出し中ユニット" << sendReadTargetUnit <<"\n";
    }

    for(int i = 0; i < sendAllUnitAdrress.size(); ++i) qDebug() << "sendAllUnitAdrress" << sendAllUnitAdrress[i].unitNo << sendAllUnitAdrress[i].adrress;
    for(int i = 0; i < useUnitAdrress.size(); ++i) qDebug() << "useUnitAdrress" << useUnitAdrress[i].unitNo;

}

void MainWindow::dequeueAllReadCmd()
{
    for (int i = cmdQueue.size() - 1; i >= 0; --i) {
        if (cmdQueue.at(i) == AllRead) {
            cmdQueue.removeAt(i);
            sendQueue.removeAt(i);
            qDebug() << "AllReadコマンド削除" << i;
        }
    }
}

void MainWindow::PingNgSlot()
{
    qDebug() << "PingNgSlot" << etPing.elapsed();
}

void MainWindow::makeObjectList()
{
    qDebug() << "makeObjectList";

    // 印刷色指定ラベルをまとめる
    // printColorLabelList = {
    //     ui->PrintingColor_Unit1, ui->PrintingColor_Unit2, ui->PrintingColor_Unit3, ui->PrintingColor_Unit4, ui->PrintingColor_Unit5,
    //     ui->PrintingColor_Unit6, ui->PrintingColor_Unit7, ui->PrintingColor_Unit8, ui->PrintingColor_Unit9, ui->PrintingColor_Unit10
    // };

    // 全体監視SP変更ラベルをまとめす
    // overallMonitorSpLabelList = {
    //     ui->SpValueLabel_Unit1, ui->SpValueLabel_Unit2, ui->SpValueLabel_Unit3, ui->SpValueLabel_Unit4, ui->SpValueLabel_Unit5,
    //     ui->SpValueLabel_Unit6, ui->SpValueLabel_Unit7, ui->SpValueLabel_Unit8, ui->SpValueLabel_Unit9, ui->SpValueLabel_Unit10
    // };
    // unitNoButtonList = {
    //     ui->UnitNoBtn_Unit1, ui->UnitNoBtn_Unit2, ui->UnitNoBtn_Unit3, ui->UnitNoBtn_Unit4, ui->UnitNoBtn_Unit5,
    //     ui->UnitNoBtn_Unit6, ui->UnitNoBtn_Unit7, ui->UnitNoBtn_Unit8, ui->UnitNoBtn_Unit9, ui->UnitNoBtn_Unit10
    // };
    // settingUnitNoButtonList = {
    //     ui->SettingUnitNoBtn_Unit1, ui->SettingUnitNoBtn_Unit2, ui->SettingUnitNoBtn_Unit3, ui->SettingUnitNoBtn_Unit4, ui->SettingUnitNoBtn_Unit5,
    //     ui->SettingUnitNoBtn_Unit6, ui->SettingUnitNoBtn_Unit7, ui->SettingUnitNoBtn_Unit8, ui->SettingUnitNoBtn_Unit9, ui->SettingUnitNoBtn_Unit10
    // };

    // RefillSolventButtonList = {
    //     ui->RefillSolventBtn_Unit1, ui->RefillSolventBtn_Unit2, ui->RefillSolventBtn_Unit3, ui->RefillSolventBtn_Unit4, ui->RefillSolventBtn_Unit5,
    //     ui->RefillSolventBtn_Unit6, ui->RefillSolventBtn_Unit7, ui->RefillSolventBtn_Unit8, ui->RefillSolventBtn_Unit9, ui->RefillSolventBtn_Unit10
    // };

    // RefillInkButtonList = {
    //     ui->RefillInkBtn_Unit1, ui->RefillInkBtn_Unit2, ui->RefillInkBtn_Unit3, ui->RefillInkBtn_Unit4, ui->RefillInkBtn_Unit5,
    //     ui->RefillInkBtn_Unit6, ui->RefillInkBtn_Unit7, ui->RefillInkBtn_Unit8, ui->RefillInkBtn_Unit9, ui->RefillInkBtn_Unit10
    // };
    //ユニット最大数に応じてパーツをまとめる
    for (int i = 0; i < UNIT_COUNT; ++i) {
        QString prnt = QString("PrintingColor_Unit%1").arg(i + 1);
        printColorLabelList.append(this->findChild<QLabel*>(prnt));
        QString setUnit = QString("SettingUnitNoBtn_Unit%1").arg(i + 1);
        settingUnitNoButtonList.append(this->findChild<QPushButton*>(setUnit));
        QString spVal = QString("SpValueLabel_Unit%1").arg(i + 1);
        overallMonitorSpLabelList.append(this->findChild<QLabel*>(spVal));
        QString unitNo = QString("UnitNoBtn_Unit%1").arg(i + 1);
        unitNoButtonList.append(this->findChild<QPushButton*>(unitNo));
        QString rflSlv = QString("RefillSolventBtn_Unit%1").arg(i + 1);
        RefillSolventButtonList.append(this->findChild<QPushButton*>(rflSlv));
        QString rflInk = QString("RefillInkBtn_Unit%1").arg(i + 1);
        RefillInkButtonList.append(this->findChild<QPushButton*>(rflInk));
        QString reset = QString("ResetBtn_Unit%1").arg(i + 1);
        ResetButtonList.append(this->findChild<QPushButton*>(reset));
        QString inLmp = QString("InLampLabel_Unit%1").arg(i + 1);
        inLampLabelList.append(this->findChild<QLabel*>(inLmp));
        QString outLmp = QString("OutLampLabel_Unit%1").arg(i + 1);
        outLampLabelList.append(this->findChild<QLabel*>(outLmp));
        QString almLmp = QString("AlmLampLabel_Unit%1").arg(i + 1);
        almLampLabelList.append(this->findChild<QLabel*>(almLmp));
        QString comLmp = QString("ComLampLabel_Unit%1").arg(i + 1);
        comLampLabelList.append(this->findChild<QLabel*>(comLmp));
        QString errLmp = QString("ErrLampLabel_Unit%1").arg(i + 1);
        errLampLabelList.append(this->findChild<QLabel*>(errLmp));
        QString pv = QString("PvValueLabel_Unit%1").arg(i + 1);
        pvValueLabelList.append(this->findChild<QLabel*>(pv));
        QString sp = QString("SpValueLabel_Unit%1").arg(i + 1);
        spValueLabelList.append(this->findChild<QLabel*>(sp));
        QString dstr = QString("DistriNoLabel_Unit%1").arg(i + 1);
        distriUnitNoList.append(this->findChild<QLabel*>(dstr));
        QString vscMntr = QString("ViscosityMonitoringLamp_Unit%1").arg(i + 1);
        viscoMntrLampList.append(this->findChild<QLabel*>(vscMntr));
        QString slvRflMntr = QString("SolventRefillMonitoringLamp_Unit%1").arg(i + 1);
        solveRefillMntrLampList.append(this->findChild<QLabel*>(slvRflMntr));
        QString inkRflMntr = QString("InkRefillMonitoringLamp_Unit%1").arg(i + 1);
        inkRefillMntrLampList.append(this->findChild<QLabel*>(inkRflMntr));
        QString slvSplShrtlMntr = QString("SolveSplyShortMonitoringLamp_Unit%1").arg(i + 1);
        solveSplyShortMntrLampList.append(this->findChild<QLabel*>(slvSplShrtlMntr));
        QString slvSplOverlMntr = QString("SolveSplyOverMonitoringLamp_Unit%1").arg(i + 1);
        solveSplyOverMntrLampList.append(this->findChild<QLabel*>(slvSplOverlMntr));
        QString commlMntr = QString("CommuniMonitoringLamp_Unit%1").arg(i + 1);
        commMntrLampList.append(this->findChild<QLabel*>(commlMntr));
    }
    // クリック検出用にイベントフィルターをインストール
    for (QLabel* lbl : printColorLabelList) {
        lbl->installEventFilter(this);
    }
    for (QLabel* lbl : overallMonitorSpLabelList) {
        lbl->installEventFilter(this);
    }
    for (int unit = 0; unit < RefillSolventButtonList.size(); ++unit) {
        QPushButton* slvPb = RefillSolventButtonList[unit];
        connect(slvPb, &QPushButton::clicked, this, [this, unit] {
            this->onRefillMonitorSolventOn(unit);
        });
        QPushButton* inkPb = RefillInkButtonList[unit];
        connect(inkPb, &QPushButton::clicked, this, [this, unit] {
            this->onRefillMonitorInkOn(unit);
        });
        QPushButton* resetPb = ResetButtonList[unit];
        connect(resetPb, &QPushButton::clicked, this, [this, unit] {
            this->onResetExe(unit);
        });
    }

    //監視画面の各種ランプ
    // inLampLabelList = {
    //     ui->InLampLabel_Unit1, ui->InLampLabel_Unit2, ui->InLampLabel_Unit3, ui->InLampLabel_Unit4, ui->InLampLabel_Unit5,
    //     ui->InLampLabel_Unit6, ui->InLampLabel_Unit7, ui->InLampLabel_Unit8, ui->InLampLabel_Unit9, ui->InLampLabel_Unit10,
    // };
    // outLampLabelList = {
    //     ui->OutLampLabel_Unit1, ui->OutLampLabel_Unit2, ui->OutLampLabel_Unit3, ui->OutLampLabel_Unit4, ui->OutLampLabel_Unit5,
    //     ui->OutLampLabel_Unit6, ui->OutLampLabel_Unit7, ui->OutLampLabel_Unit8, ui->OutLampLabel_Unit9, ui->OutLampLabel_Unit10,
    // };
    // almLampLabelList = {
    //     ui->AlmLampLabel_Unit1, ui->AlmLampLabel_Unit2, ui->AlmLampLabel_Unit3, ui->AlmLampLabel_Unit4, ui->AlmLampLabel_Unit5,
    //     ui->AlmLampLabel_Unit6, ui->AlmLampLabel_Unit7, ui->AlmLampLabel_Unit8, ui->AlmLampLabel_Unit9, ui->AlmLampLabel_Unit10,
    // };
    // comLampLabelList = {
    //     ui->ComLampLabel_Unit1, ui->ComLampLabel_Unit2, ui->ComLampLabel_Unit3, ui->ComLampLabel_Unit4, ui->ComLampLabel_Unit5,
    //     ui->ComLampLabel_Unit6, ui->ComLampLabel_Unit7, ui->ComLampLabel_Unit8, ui->ComLampLabel_Unit9, ui->ComLampLabel_Unit10,
    // };
    // errLampLabelList = {
    //     ui->ErrLampLabel_Unit1, ui->ErrLampLabel_Unit2, ui->ErrLampLabel_Unit3, ui->ErrLampLabel_Unit4, ui->ErrLampLabel_Unit5,
    //     ui->ErrLampLabel_Unit6, ui->ErrLampLabel_Unit7, ui->ErrLampLabel_Unit8, ui->ErrLampLabel_Unit9, ui->ErrLampLabel_Unit10,
    // };
    //現在粘度値
    // pvValueLabelList = {
    //     ui->PvValueLabel_Unit1, ui->PvValueLabel_Unit2, ui->PvValueLabel_Unit3, ui->PvValueLabel_Unit4, ui->PvValueLabel_Unit5,
    //     ui->PvValueLabel_Unit6, ui->PvValueLabel_Unit7, ui->PvValueLabel_Unit8, ui->PvValueLabel_Unit9, ui->PvValueLabel_Unit10,
    // };
    //設定粘度値
    // spValueLabelList = {
    //     ui->SpValueLabel_Unit1, ui->SpValueLabel_Unit2, ui->SpValueLabel_Unit3, ui->SpValueLabel_Unit4, ui->SpValueLabel_Unit5,
    //     ui->SpValueLabel_Unit6, ui->SpValueLabel_Unit7, ui->SpValueLabel_Unit8, ui->SpValueLabel_Unit9, ui->SpValueLabel_Unit10,
    // };

    //振分設定ラジオボタン制御
    distriRadioButtons = {
        { ui->No1PB_Unit1,  ui->No2PB_Unit1,  ui->NousePB_Unit1 },
        { ui->No1PB_Unit2,  ui->No2PB_Unit2,  ui->NousePB_Unit2 },
        { ui->No1PB_Unit3,  ui->No2PB_Unit3,  ui->NousePB_Unit3 },
        { ui->No1PB_Unit4,  ui->No2PB_Unit4,  ui->NousePB_Unit4 },
        { ui->No1PB_Unit5,  ui->No2PB_Unit5,  ui->NousePB_Unit5 },
        { ui->No1PB_Unit6,  ui->No2PB_Unit6,  ui->NousePB_Unit6 },
        { ui->No1PB_Unit7,  ui->No2PB_Unit7,  ui->NousePB_Unit7 },
        { ui->No1PB_Unit8,  ui->No2PB_Unit8,  ui->NousePB_Unit8 },
        // { ui->No1PB_Unit9,  ui->No2PB_Unit9,  ui->NousePB_Unit9 },
        // { ui->No1PB_Unit10, ui->No2PB_Unit10, ui->NousePB_Unit10}
    };

    unitGroupBox = {
        { ui->groupBox_Unit1,  ui->errorGroupBox_Unit1,  ui->distrGroupBox_Unit1 },
        { ui->groupBox_Unit2,  ui->errorGroupBox_Unit2,  ui->distrGroupBox_Unit2 },
        { ui->groupBox_Unit3,  ui->errorGroupBox_Unit3,  ui->distrGroupBox_Unit3 },
        { ui->groupBox_Unit4,  ui->errorGroupBox_Unit4,  ui->distrGroupBox_Unit4 },
        { ui->groupBox_Unit5,  ui->errorGroupBox_Unit5,  ui->distrGroupBox_Unit5 },
        { ui->groupBox_Unit6,  ui->errorGroupBox_Unit6,  ui->distrGroupBox_Unit6 },
        { ui->groupBox_Unit7,  ui->errorGroupBox_Unit7,  ui->distrGroupBox_Unit7 },
        { ui->groupBox_Unit8,  ui->errorGroupBox_Unit8,  ui->distrGroupBox_Unit8 },
        // { ui->groupBox_Unit9,  ui->errorGroupBox_Unit9,  ui->distrGroupBox_Unit9 },
        // { ui->groupBox_Unit10, ui->errorGroupBox_Unit10, ui->distrGroupBox_Unit10}
    };

    //振分ユニットNoラベル登録
    // distriUnitNoList = {
    //     ui->DistriNoLabel_Unit1, ui->DistriNoLabel_Unit2, ui->DistriNoLabel_Unit3, ui->DistriNoLabel_Unit4, ui->DistriNoLabel_Unit5,
    //     ui->DistriNoLabel_Unit6, ui->DistriNoLabel_Unit7, ui->DistriNoLabel_Unit8, ui->DistriNoLabel_Unit9, ui->DistriNoLabel_Unit10
    // };

    //異常詳細各種ランプ
    // viscoMntrLampList = {
    //     ui->ViscosityMonitoringLamp_Unit1, ui->ViscosityMonitoringLamp_Unit2, ui->ViscosityMonitoringLamp_Unit3, ui->ViscosityMonitoringLamp_Unit4, ui->ViscosityMonitoringLamp_Unit5,
    //     ui->ViscosityMonitoringLamp_Unit6, ui->ViscosityMonitoringLamp_Unit7, ui->ViscosityMonitoringLamp_Unit8, ui->ViscosityMonitoringLamp_Unit9, ui->ViscosityMonitoringLamp_Unit10
    // };
    // solveRefillMntrLampList = {
    //     ui->SolventRefillMonitoringLamp_Unit1, ui->SolventRefillMonitoringLamp_Unit2, ui->SolventRefillMonitoringLamp_Unit3, ui->SolventRefillMonitoringLamp_Unit4, ui->SolventRefillMonitoringLamp_Unit5,
    //     ui->SolventRefillMonitoringLamp_Unit6, ui->SolventRefillMonitoringLamp_Unit7, ui->SolventRefillMonitoringLamp_Unit8, ui->SolventRefillMonitoringLamp_Unit9, ui->SolventRefillMonitoringLamp_Unit10
    // };
    // inkRefillMntrLampList = {
    //     ui->InkRefillMonitoringLamp_Unit1, ui->InkRefillMonitoringLamp_Unit2, ui->InkRefillMonitoringLamp_Unit3, ui->InkRefillMonitoringLamp_Unit4, ui->InkRefillMonitoringLamp_Unit5,
    //     ui->InkRefillMonitoringLamp_Unit6, ui->InkRefillMonitoringLamp_Unit7, ui->InkRefillMonitoringLamp_Unit8, ui->InkRefillMonitoringLamp_Unit9, ui->InkRefillMonitoringLamp_Unit10
    // };
    // solveSplyShortMntrLampList = {
    //     ui->SolveSplyShortMonitoringLamp_Unit1, ui->SolveSplyShortMonitoringLamp_Unit2, ui->SolveSplyShortMonitoringLamp_Unit3, ui->SolveSplyShortMonitoringLamp_Unit4, ui->SolveSplyShortMonitoringLamp_Unit5,
    //     ui->SolveSplyShortMonitoringLamp_Unit6, ui->SolveSplyShortMonitoringLamp_Unit7, ui->SolveSplyShortMonitoringLamp_Unit8, ui->SolveSplyShortMonitoringLamp_Unit9, ui->SolveSplyShortMonitoringLamp_Unit10
    // };
    // solveSplyOverMntrLampList = {
    //     ui->SolveSplyOverMonitoringLamp_Unit1, ui->SolveSplyOverMonitoringLamp_Unit2, ui->SolveSplyOverMonitoringLamp_Unit3, ui->SolveSplyOverMonitoringLamp_Unit4, ui->SolveSplyOverMonitoringLamp_Unit5,
    //     ui->SolveSplyOverMonitoringLamp_Unit6, ui->SolveSplyOverMonitoringLamp_Unit7, ui->SolveSplyOverMonitoringLamp_Unit8, ui->SolveSplyOverMonitoringLamp_Unit9, ui->SolveSplyOverMonitoringLamp_Unit10
    // };
    // commMntrLampList = {
    //     ui->CommuniMonitoringLamp_Unit1, ui->CommuniMonitoringLamp_Unit2, ui->CommuniMonitoringLamp_Unit3, ui->CommuniMonitoringLamp_Unit4, ui->CommuniMonitoringLamp_Unit5,
    //     ui->CommuniMonitoringLamp_Unit6, ui->CommuniMonitoringLamp_Unit7, ui->CommuniMonitoringLamp_Unit8, ui->CommuniMonitoringLamp_Unit9, ui->CommuniMonitoringLamp_Unit10
    // };

    //システム ユニット毎のパラメータリスト
    unitParameterList.resize(UNIT_COUNT);
    unitParameterList[UNIT_NO1] = {
        ui->c00LE_Unit1, ui->c01LE_Unit1, ui->c02LE_Unit1, ui->c03LE_Unit1, ui->c04LE_Unit1, ui->c05LE_Unit1, ui->c06LE_Unit1, ui->c07LE_Unit1, ui->c08LE_Unit1, ui->c09LE_Unit1,
        ui->c10LE_Unit1, ui->c11LE_Unit1, ui->c12LE_Unit1, ui->c13LE_Unit1, ui->c14LE_Unit1, ui->c15LE_Unit1, ui->c16LE_Unit1, ui->c17LE_Unit1, ui->c18LE_Unit1, ui->c19LE_Unit1,
        ui->c20LE_Unit1, ui->c21LE_Unit1, ui->c22LE_Unit1, ui->c23LE_Unit1, ui->c24LE_Unit1, ui->c25LE_Unit1, ui->c26LE_Unit1, ui->c27LE_Unit1, ui->c28LE_Unit1, ui->c29LE_Unit1,
        ui->c30LE_Unit1, ui->c31LE_Unit1, ui->c32LE_Unit1, ui->c33LE_Unit1, ui->c34LE_Unit1, ui->c35LE_Unit1, ui->c36LE_Unit1, ui->c37LE_Unit1, ui->c38LE_Unit1, ui->c39LE_Unit1,
        ui->c40LE_Unit1, ui->c41LE_Unit1, ui->c42LE_Unit1, ui->c43LE_Unit1, ui->c44LE_Unit1, ui->c45LE_Unit1, ui->c46LE_Unit1, ui->c47LE_Unit1, ui->c48LE_Unit1, ui->c49LE_Unit1,
        ui->c50LE_Unit1, ui->c51LE_Unit1, ui->c52LE_Unit1, ui->c53LE_Unit1, ui->c54LE_Unit1, ui->c55LE_Unit1, ui->c56LE_Unit1, ui->c57LE_Unit1, ui->c58LE_Unit1, ui->c59LE_Unit1,
        ui->c60LE_Unit1, ui->c61LE_Unit1, ui->c62LE_Unit1, ui->c63LE_Unit1, ui->c64LE_Unit1, ui->c65LE_Unit1, ui->c66LE_Unit1, ui->c67LE_Unit1, ui->c68LE_Unit1, ui->c69LE_Unit1,
        ui->c70LE_Unit1, ui->c71LE_Unit1, ui->c72LE_Unit1, ui->c73LE_Unit1, ui->c74LE_Unit1, ui->c75LE_Unit1, ui->c76LE_Unit1, ui->c77LE_Unit1, ui->c78LE_Unit1, ui->c79LE_Unit1,
        ui->c80LE_Unit1, ui->c81LE_Unit1, ui->c82LE_Unit1, ui->c83LE_Unit1, ui->c84LE_Unit1, ui->c85LE_Unit1, ui->c86LE_Unit1, ui->c87LE_Unit1, ui->c88LE_Unit1, ui->c89LE_Unit1,
        ui->c90LE_Unit1, ui->c91LE_Unit1, ui->c92LE_Unit1, ui->c93LE_Unit1, ui->c94LE_Unit1, ui->c95LE_Unit1, ui->c96LE_Unit1, ui->c97LE_Unit1, ui->c98LE_Unit1, ui->c99LE_Unit1,
    };
    unitParameterList[UNIT_NO2] = {
        ui->c00LE_Unit2, ui->c01LE_Unit2, ui->c02LE_Unit2, ui->c03LE_Unit2, ui->c04LE_Unit2, ui->c05LE_Unit2, ui->c06LE_Unit2, ui->c07LE_Unit2, ui->c08LE_Unit2, ui->c09LE_Unit2,
        ui->c10LE_Unit2, ui->c11LE_Unit2, ui->c12LE_Unit2, ui->c13LE_Unit2, ui->c14LE_Unit2, ui->c15LE_Unit2, ui->c16LE_Unit2, ui->c17LE_Unit2, ui->c18LE_Unit2, ui->c19LE_Unit2,
        ui->c20LE_Unit2, ui->c21LE_Unit2, ui->c22LE_Unit2, ui->c23LE_Unit2, ui->c24LE_Unit2, ui->c25LE_Unit2, ui->c26LE_Unit2, ui->c27LE_Unit2, ui->c28LE_Unit2, ui->c29LE_Unit2,
        ui->c30LE_Unit2, ui->c31LE_Unit2, ui->c32LE_Unit2, ui->c33LE_Unit2, ui->c34LE_Unit2, ui->c35LE_Unit2, ui->c36LE_Unit2, ui->c37LE_Unit2, ui->c38LE_Unit2, ui->c39LE_Unit2,
        ui->c40LE_Unit2, ui->c41LE_Unit2, ui->c42LE_Unit2, ui->c43LE_Unit2, ui->c44LE_Unit2, ui->c45LE_Unit2, ui->c46LE_Unit2, ui->c47LE_Unit2, ui->c48LE_Unit2, ui->c49LE_Unit2,
        ui->c50LE_Unit2, ui->c51LE_Unit2, ui->c52LE_Unit2, ui->c53LE_Unit2, ui->c54LE_Unit2, ui->c55LE_Unit2, ui->c56LE_Unit2, ui->c57LE_Unit2, ui->c58LE_Unit2, ui->c59LE_Unit2,
        ui->c60LE_Unit2, ui->c61LE_Unit2, ui->c62LE_Unit2, ui->c63LE_Unit2, ui->c64LE_Unit2, ui->c65LE_Unit2, ui->c66LE_Unit2, ui->c67LE_Unit2, ui->c68LE_Unit2, ui->c69LE_Unit2,
        ui->c70LE_Unit2, ui->c71LE_Unit2, ui->c72LE_Unit2, ui->c73LE_Unit2, ui->c74LE_Unit2, ui->c75LE_Unit2, ui->c76LE_Unit2, ui->c77LE_Unit2, ui->c78LE_Unit2, ui->c79LE_Unit2,
        ui->c80LE_Unit2, ui->c81LE_Unit2, ui->c82LE_Unit2, ui->c83LE_Unit2, ui->c84LE_Unit2, ui->c85LE_Unit2, ui->c86LE_Unit2, ui->c87LE_Unit2, ui->c88LE_Unit2, ui->c89LE_Unit2,
        ui->c90LE_Unit2, ui->c91LE_Unit2, ui->c92LE_Unit2, ui->c93LE_Unit2, ui->c94LE_Unit2, ui->c95LE_Unit2, ui->c96LE_Unit2, ui->c97LE_Unit2, ui->c98LE_Unit2, ui->c99LE_Unit2,
    };
    unitParameterList[UNIT_NO3] = {
        ui->c00LE_Unit3, ui->c01LE_Unit3, ui->c02LE_Unit3, ui->c03LE_Unit3, ui->c04LE_Unit3, ui->c05LE_Unit3, ui->c06LE_Unit3, ui->c07LE_Unit3, ui->c08LE_Unit3, ui->c09LE_Unit3,
        ui->c10LE_Unit3, ui->c11LE_Unit3, ui->c12LE_Unit3, ui->c13LE_Unit3, ui->c14LE_Unit3, ui->c15LE_Unit3, ui->c16LE_Unit3, ui->c17LE_Unit3, ui->c18LE_Unit3, ui->c19LE_Unit3,
        ui->c20LE_Unit3, ui->c21LE_Unit3, ui->c22LE_Unit3, ui->c23LE_Unit3, ui->c24LE_Unit3, ui->c25LE_Unit3, ui->c26LE_Unit3, ui->c27LE_Unit3, ui->c28LE_Unit3, ui->c29LE_Unit3,
        ui->c30LE_Unit3, ui->c31LE_Unit3, ui->c32LE_Unit3, ui->c33LE_Unit3, ui->c34LE_Unit3, ui->c35LE_Unit3, ui->c36LE_Unit3, ui->c37LE_Unit3, ui->c38LE_Unit3, ui->c39LE_Unit3,
        ui->c40LE_Unit3, ui->c41LE_Unit3, ui->c42LE_Unit3, ui->c43LE_Unit3, ui->c44LE_Unit3, ui->c45LE_Unit3, ui->c46LE_Unit3, ui->c47LE_Unit3, ui->c48LE_Unit3, ui->c49LE_Unit3,
        ui->c50LE_Unit3, ui->c51LE_Unit3, ui->c52LE_Unit3, ui->c53LE_Unit3, ui->c54LE_Unit3, ui->c55LE_Unit3, ui->c56LE_Unit3, ui->c57LE_Unit3, ui->c58LE_Unit3, ui->c59LE_Unit3,
        ui->c60LE_Unit3, ui->c61LE_Unit3, ui->c62LE_Unit3, ui->c63LE_Unit3, ui->c64LE_Unit3, ui->c65LE_Unit3, ui->c66LE_Unit3, ui->c67LE_Unit3, ui->c68LE_Unit3, ui->c69LE_Unit3,
        ui->c70LE_Unit3, ui->c71LE_Unit3, ui->c72LE_Unit3, ui->c73LE_Unit3, ui->c74LE_Unit3, ui->c75LE_Unit3, ui->c76LE_Unit3, ui->c77LE_Unit3, ui->c78LE_Unit3, ui->c79LE_Unit3,
        ui->c80LE_Unit3, ui->c81LE_Unit3, ui->c82LE_Unit3, ui->c83LE_Unit3, ui->c84LE_Unit3, ui->c85LE_Unit3, ui->c86LE_Unit3, ui->c87LE_Unit3, ui->c88LE_Unit3, ui->c89LE_Unit3,
        ui->c90LE_Unit3, ui->c91LE_Unit3, ui->c92LE_Unit3, ui->c93LE_Unit3, ui->c94LE_Unit3, ui->c95LE_Unit3, ui->c96LE_Unit3, ui->c97LE_Unit3, ui->c98LE_Unit3, ui->c99LE_Unit3,
    };
    unitParameterList[UNIT_NO4] = {
        ui->c00LE_Unit4, ui->c01LE_Unit4, ui->c02LE_Unit4, ui->c03LE_Unit4, ui->c04LE_Unit4, ui->c05LE_Unit4, ui->c06LE_Unit4, ui->c07LE_Unit4, ui->c08LE_Unit4, ui->c09LE_Unit4,
        ui->c10LE_Unit4, ui->c11LE_Unit4, ui->c12LE_Unit4, ui->c13LE_Unit4, ui->c14LE_Unit4, ui->c15LE_Unit4, ui->c16LE_Unit4, ui->c17LE_Unit4, ui->c18LE_Unit4, ui->c19LE_Unit4,
        ui->c20LE_Unit4, ui->c21LE_Unit4, ui->c22LE_Unit4, ui->c23LE_Unit4, ui->c24LE_Unit4, ui->c25LE_Unit4, ui->c26LE_Unit4, ui->c27LE_Unit4, ui->c28LE_Unit4, ui->c29LE_Unit4,
        ui->c30LE_Unit4, ui->c31LE_Unit4, ui->c32LE_Unit4, ui->c33LE_Unit4, ui->c34LE_Unit4, ui->c35LE_Unit4, ui->c36LE_Unit4, ui->c37LE_Unit4, ui->c38LE_Unit4, ui->c39LE_Unit4,
        ui->c40LE_Unit4, ui->c41LE_Unit4, ui->c42LE_Unit4, ui->c43LE_Unit4, ui->c44LE_Unit4, ui->c45LE_Unit4, ui->c46LE_Unit4, ui->c47LE_Unit4, ui->c48LE_Unit4, ui->c49LE_Unit4,
        ui->c50LE_Unit4, ui->c51LE_Unit4, ui->c52LE_Unit4, ui->c53LE_Unit4, ui->c54LE_Unit4, ui->c55LE_Unit4, ui->c56LE_Unit4, ui->c57LE_Unit4, ui->c58LE_Unit4, ui->c59LE_Unit4,
        ui->c60LE_Unit4, ui->c61LE_Unit4, ui->c62LE_Unit4, ui->c63LE_Unit4, ui->c64LE_Unit4, ui->c65LE_Unit4, ui->c66LE_Unit4, ui->c67LE_Unit4, ui->c68LE_Unit4, ui->c69LE_Unit4,
        ui->c70LE_Unit4, ui->c71LE_Unit4, ui->c72LE_Unit4, ui->c73LE_Unit4, ui->c74LE_Unit4, ui->c75LE_Unit4, ui->c76LE_Unit4, ui->c77LE_Unit4, ui->c78LE_Unit4, ui->c79LE_Unit4,
        ui->c80LE_Unit4, ui->c81LE_Unit4, ui->c82LE_Unit4, ui->c83LE_Unit4, ui->c84LE_Unit4, ui->c85LE_Unit4, ui->c86LE_Unit4, ui->c87LE_Unit4, ui->c88LE_Unit4, ui->c89LE_Unit4,
        ui->c90LE_Unit4, ui->c91LE_Unit4, ui->c92LE_Unit4, ui->c93LE_Unit4, ui->c94LE_Unit4, ui->c95LE_Unit4, ui->c96LE_Unit4, ui->c97LE_Unit4, ui->c98LE_Unit4, ui->c99LE_Unit4,
    };
    unitParameterList[UNIT_NO5] = {
        ui->c00LE_Unit5, ui->c01LE_Unit5, ui->c02LE_Unit5, ui->c03LE_Unit5, ui->c04LE_Unit5, ui->c05LE_Unit5, ui->c06LE_Unit5, ui->c07LE_Unit5, ui->c08LE_Unit5, ui->c09LE_Unit5,
        ui->c10LE_Unit5, ui->c11LE_Unit5, ui->c12LE_Unit5, ui->c13LE_Unit5, ui->c14LE_Unit5, ui->c15LE_Unit5, ui->c16LE_Unit5, ui->c17LE_Unit5, ui->c18LE_Unit5, ui->c19LE_Unit5,
        ui->c20LE_Unit5, ui->c21LE_Unit5, ui->c22LE_Unit5, ui->c23LE_Unit5, ui->c24LE_Unit5, ui->c25LE_Unit5, ui->c26LE_Unit5, ui->c27LE_Unit5, ui->c28LE_Unit5, ui->c29LE_Unit5,
        ui->c30LE_Unit5, ui->c31LE_Unit5, ui->c32LE_Unit5, ui->c33LE_Unit5, ui->c34LE_Unit5, ui->c35LE_Unit5, ui->c36LE_Unit5, ui->c37LE_Unit5, ui->c38LE_Unit5, ui->c39LE_Unit5,
        ui->c40LE_Unit5, ui->c41LE_Unit5, ui->c42LE_Unit5, ui->c43LE_Unit5, ui->c44LE_Unit5, ui->c45LE_Unit5, ui->c46LE_Unit5, ui->c47LE_Unit5, ui->c48LE_Unit5, ui->c49LE_Unit5,
        ui->c50LE_Unit5, ui->c51LE_Unit5, ui->c52LE_Unit5, ui->c53LE_Unit5, ui->c54LE_Unit5, ui->c55LE_Unit5, ui->c56LE_Unit5, ui->c57LE_Unit5, ui->c58LE_Unit5, ui->c59LE_Unit5,
        ui->c60LE_Unit5, ui->c61LE_Unit5, ui->c62LE_Unit5, ui->c63LE_Unit5, ui->c64LE_Unit5, ui->c65LE_Unit5, ui->c66LE_Unit5, ui->c67LE_Unit5, ui->c68LE_Unit5, ui->c69LE_Unit5,
        ui->c70LE_Unit5, ui->c71LE_Unit5, ui->c72LE_Unit5, ui->c73LE_Unit5, ui->c74LE_Unit5, ui->c75LE_Unit5, ui->c76LE_Unit5, ui->c77LE_Unit5, ui->c78LE_Unit5, ui->c79LE_Unit5,
        ui->c80LE_Unit5, ui->c81LE_Unit5, ui->c82LE_Unit5, ui->c83LE_Unit5, ui->c84LE_Unit5, ui->c85LE_Unit5, ui->c86LE_Unit5, ui->c87LE_Unit5, ui->c88LE_Unit5, ui->c89LE_Unit5,
        ui->c90LE_Unit5, ui->c91LE_Unit5, ui->c92LE_Unit5, ui->c93LE_Unit5, ui->c94LE_Unit5, ui->c95LE_Unit5, ui->c96LE_Unit5, ui->c97LE_Unit5, ui->c98LE_Unit5, ui->c99LE_Unit5,
    };
    unitParameterList[UNIT_NO6] = {
        ui->c00LE_Unit6, ui->c01LE_Unit6, ui->c02LE_Unit6, ui->c03LE_Unit6, ui->c04LE_Unit6, ui->c05LE_Unit6, ui->c06LE_Unit6, ui->c07LE_Unit6, ui->c08LE_Unit6, ui->c09LE_Unit6,
        ui->c10LE_Unit6, ui->c11LE_Unit6, ui->c12LE_Unit6, ui->c13LE_Unit6, ui->c14LE_Unit6, ui->c15LE_Unit6, ui->c16LE_Unit6, ui->c17LE_Unit6, ui->c18LE_Unit6, ui->c19LE_Unit6,
        ui->c20LE_Unit6, ui->c21LE_Unit6, ui->c22LE_Unit6, ui->c23LE_Unit6, ui->c24LE_Unit6, ui->c25LE_Unit6, ui->c26LE_Unit6, ui->c27LE_Unit6, ui->c28LE_Unit6, ui->c29LE_Unit6,
        ui->c30LE_Unit6, ui->c31LE_Unit6, ui->c32LE_Unit6, ui->c33LE_Unit6, ui->c34LE_Unit6, ui->c35LE_Unit6, ui->c36LE_Unit6, ui->c37LE_Unit6, ui->c38LE_Unit6, ui->c39LE_Unit6,
        ui->c40LE_Unit6, ui->c41LE_Unit6, ui->c42LE_Unit6, ui->c43LE_Unit6, ui->c44LE_Unit6, ui->c45LE_Unit6, ui->c46LE_Unit6, ui->c47LE_Unit6, ui->c48LE_Unit6, ui->c49LE_Unit6,
        ui->c50LE_Unit6, ui->c51LE_Unit6, ui->c52LE_Unit6, ui->c53LE_Unit6, ui->c54LE_Unit6, ui->c55LE_Unit6, ui->c56LE_Unit6, ui->c57LE_Unit6, ui->c58LE_Unit6, ui->c59LE_Unit6,
        ui->c60LE_Unit6, ui->c61LE_Unit6, ui->c62LE_Unit6, ui->c63LE_Unit6, ui->c64LE_Unit6, ui->c65LE_Unit6, ui->c66LE_Unit6, ui->c67LE_Unit6, ui->c68LE_Unit6, ui->c69LE_Unit6,
        ui->c70LE_Unit6, ui->c71LE_Unit6, ui->c72LE_Unit6, ui->c73LE_Unit6, ui->c74LE_Unit6, ui->c75LE_Unit6, ui->c76LE_Unit6, ui->c77LE_Unit6, ui->c78LE_Unit6, ui->c79LE_Unit6,
        ui->c80LE_Unit6, ui->c81LE_Unit6, ui->c82LE_Unit6, ui->c83LE_Unit6, ui->c84LE_Unit6, ui->c85LE_Unit6, ui->c86LE_Unit6, ui->c87LE_Unit6, ui->c88LE_Unit6, ui->c89LE_Unit6,
        ui->c90LE_Unit6, ui->c91LE_Unit6, ui->c92LE_Unit6, ui->c93LE_Unit6, ui->c94LE_Unit6, ui->c95LE_Unit6, ui->c96LE_Unit6, ui->c97LE_Unit6, ui->c98LE_Unit6, ui->c99LE_Unit6,
    };
    unitParameterList[UNIT_NO7] = {
        ui->c00LE_Unit7, ui->c01LE_Unit7, ui->c02LE_Unit7, ui->c03LE_Unit7, ui->c04LE_Unit7, ui->c05LE_Unit7, ui->c06LE_Unit7, ui->c07LE_Unit7, ui->c08LE_Unit7, ui->c09LE_Unit7,
        ui->c10LE_Unit7, ui->c11LE_Unit7, ui->c12LE_Unit7, ui->c13LE_Unit7, ui->c14LE_Unit7, ui->c15LE_Unit7, ui->c16LE_Unit7, ui->c17LE_Unit7, ui->c18LE_Unit7, ui->c19LE_Unit7,
        ui->c20LE_Unit7, ui->c21LE_Unit7, ui->c22LE_Unit7, ui->c23LE_Unit7, ui->c24LE_Unit7, ui->c25LE_Unit7, ui->c26LE_Unit7, ui->c27LE_Unit7, ui->c28LE_Unit7, ui->c29LE_Unit7,
        ui->c30LE_Unit7, ui->c31LE_Unit7, ui->c32LE_Unit7, ui->c33LE_Unit7, ui->c34LE_Unit7, ui->c35LE_Unit7, ui->c36LE_Unit7, ui->c37LE_Unit7, ui->c38LE_Unit7, ui->c39LE_Unit7,
        ui->c40LE_Unit7, ui->c41LE_Unit7, ui->c42LE_Unit7, ui->c43LE_Unit7, ui->c44LE_Unit7, ui->c45LE_Unit7, ui->c46LE_Unit7, ui->c47LE_Unit7, ui->c48LE_Unit7, ui->c49LE_Unit7,
        ui->c50LE_Unit7, ui->c51LE_Unit7, ui->c52LE_Unit7, ui->c53LE_Unit7, ui->c54LE_Unit7, ui->c55LE_Unit7, ui->c56LE_Unit7, ui->c57LE_Unit7, ui->c58LE_Unit7, ui->c59LE_Unit7,
        ui->c60LE_Unit7, ui->c61LE_Unit7, ui->c62LE_Unit7, ui->c63LE_Unit7, ui->c64LE_Unit7, ui->c65LE_Unit7, ui->c66LE_Unit7, ui->c67LE_Unit7, ui->c68LE_Unit7, ui->c69LE_Unit7,
        ui->c70LE_Unit7, ui->c71LE_Unit7, ui->c72LE_Unit7, ui->c73LE_Unit7, ui->c74LE_Unit7, ui->c75LE_Unit7, ui->c76LE_Unit7, ui->c77LE_Unit7, ui->c78LE_Unit7, ui->c79LE_Unit7,
        ui->c80LE_Unit7, ui->c81LE_Unit7, ui->c82LE_Unit7, ui->c83LE_Unit7, ui->c84LE_Unit7, ui->c85LE_Unit7, ui->c86LE_Unit7, ui->c87LE_Unit7, ui->c88LE_Unit7, ui->c89LE_Unit7,
        ui->c90LE_Unit7, ui->c91LE_Unit7, ui->c92LE_Unit7, ui->c93LE_Unit7, ui->c94LE_Unit7, ui->c95LE_Unit7, ui->c96LE_Unit7, ui->c97LE_Unit7, ui->c98LE_Unit7, ui->c99LE_Unit7,
    };
    unitParameterList[UNIT_NO8] = {
        ui->c00LE_Unit8, ui->c01LE_Unit8, ui->c02LE_Unit8, ui->c03LE_Unit8, ui->c04LE_Unit8, ui->c05LE_Unit8, ui->c06LE_Unit8, ui->c07LE_Unit8, ui->c08LE_Unit8, ui->c09LE_Unit8,
        ui->c10LE_Unit8, ui->c11LE_Unit8, ui->c12LE_Unit8, ui->c13LE_Unit8, ui->c14LE_Unit8, ui->c15LE_Unit8, ui->c16LE_Unit8, ui->c17LE_Unit8, ui->c18LE_Unit8, ui->c19LE_Unit8,
        ui->c20LE_Unit8, ui->c21LE_Unit8, ui->c22LE_Unit8, ui->c23LE_Unit8, ui->c24LE_Unit8, ui->c25LE_Unit8, ui->c26LE_Unit8, ui->c27LE_Unit8, ui->c28LE_Unit8, ui->c29LE_Unit8,
        ui->c30LE_Unit8, ui->c31LE_Unit8, ui->c32LE_Unit8, ui->c33LE_Unit8, ui->c34LE_Unit8, ui->c35LE_Unit8, ui->c36LE_Unit8, ui->c37LE_Unit8, ui->c38LE_Unit8, ui->c39LE_Unit8,
        ui->c40LE_Unit8, ui->c41LE_Unit8, ui->c42LE_Unit8, ui->c43LE_Unit8, ui->c44LE_Unit8, ui->c45LE_Unit8, ui->c46LE_Unit8, ui->c47LE_Unit8, ui->c48LE_Unit8, ui->c49LE_Unit8,
        ui->c50LE_Unit8, ui->c51LE_Unit8, ui->c52LE_Unit8, ui->c53LE_Unit8, ui->c54LE_Unit8, ui->c55LE_Unit8, ui->c56LE_Unit8, ui->c57LE_Unit8, ui->c58LE_Unit8, ui->c59LE_Unit8,
        ui->c60LE_Unit8, ui->c61LE_Unit8, ui->c62LE_Unit8, ui->c63LE_Unit8, ui->c64LE_Unit8, ui->c65LE_Unit8, ui->c66LE_Unit8, ui->c67LE_Unit8, ui->c68LE_Unit8, ui->c69LE_Unit8,
        ui->c70LE_Unit8, ui->c71LE_Unit8, ui->c72LE_Unit8, ui->c73LE_Unit8, ui->c74LE_Unit8, ui->c75LE_Unit8, ui->c76LE_Unit8, ui->c77LE_Unit8, ui->c78LE_Unit8, ui->c79LE_Unit8,
        ui->c80LE_Unit8, ui->c81LE_Unit8, ui->c82LE_Unit8, ui->c83LE_Unit8, ui->c84LE_Unit8, ui->c85LE_Unit8, ui->c86LE_Unit8, ui->c87LE_Unit8, ui->c88LE_Unit8, ui->c89LE_Unit8,
        ui->c90LE_Unit8, ui->c91LE_Unit8, ui->c92LE_Unit8, ui->c93LE_Unit8, ui->c94LE_Unit8, ui->c95LE_Unit8, ui->c96LE_Unit8, ui->c97LE_Unit8, ui->c98LE_Unit8, ui->c99LE_Unit8,
    };
    // unitParameterList[UNIT_NO9] = {
    //     ui->c00LE_Unit9, ui->c01LE_Unit9, ui->c02LE_Unit9, ui->c03LE_Unit9, ui->c04LE_Unit9, ui->c05LE_Unit9, ui->c06LE_Unit9, ui->c07LE_Unit9, ui->c08LE_Unit9, ui->c09LE_Unit9,
    //     ui->c10LE_Unit9, ui->c11LE_Unit9, ui->c12LE_Unit9, ui->c13LE_Unit9, ui->c14LE_Unit9, ui->c15LE_Unit9, ui->c16LE_Unit9, ui->c17LE_Unit9, ui->c18LE_Unit9, ui->c19LE_Unit9,
    //     ui->c20LE_Unit9, ui->c21LE_Unit9, ui->c22LE_Unit9, ui->c23LE_Unit9, ui->c24LE_Unit9, ui->c25LE_Unit9, ui->c26LE_Unit9, ui->c27LE_Unit9, ui->c28LE_Unit9, ui->c29LE_Unit9,
    //     ui->c30LE_Unit9, ui->c31LE_Unit9, ui->c32LE_Unit9, ui->c33LE_Unit9, ui->c34LE_Unit9, ui->c35LE_Unit9, ui->c36LE_Unit9, ui->c37LE_Unit9, ui->c38LE_Unit9, ui->c39LE_Unit9,
    //     ui->c40LE_Unit9, ui->c41LE_Unit9, ui->c42LE_Unit9, ui->c43LE_Unit9, ui->c44LE_Unit9, ui->c45LE_Unit9, ui->c46LE_Unit9, ui->c47LE_Unit9, ui->c48LE_Unit9, ui->c49LE_Unit9,
    //     ui->c50LE_Unit9, ui->c51LE_Unit9, ui->c52LE_Unit9, ui->c53LE_Unit9, ui->c54LE_Unit9, ui->c55LE_Unit9, ui->c56LE_Unit9, ui->c57LE_Unit9, ui->c58LE_Unit9, ui->c59LE_Unit9,
    //     ui->c60LE_Unit9, ui->c61LE_Unit9, ui->c62LE_Unit9, ui->c63LE_Unit9, ui->c64LE_Unit9, ui->c65LE_Unit9, ui->c66LE_Unit9, ui->c67LE_Unit9, ui->c68LE_Unit9, ui->c69LE_Unit9,
    //     ui->c70LE_Unit9, ui->c71LE_Unit9, ui->c72LE_Unit9, ui->c73LE_Unit9, ui->c74LE_Unit9, ui->c75LE_Unit9, ui->c76LE_Unit9, ui->c77LE_Unit9, ui->c78LE_Unit9, ui->c79LE_Unit9,
    //     ui->c80LE_Unit9, ui->c81LE_Unit9, ui->c82LE_Unit9, ui->c83LE_Unit9, ui->c84LE_Unit9, ui->c85LE_Unit9, ui->c86LE_Unit9, ui->c87LE_Unit9, ui->c88LE_Unit9, ui->c89LE_Unit9,
    //     ui->c90LE_Unit9, ui->c91LE_Unit9, ui->c92LE_Unit9, ui->c93LE_Unit9, ui->c94LE_Unit9, ui->c95LE_Unit9, ui->c96LE_Unit9, ui->c97LE_Unit9, ui->c98LE_Unit9, ui->c99LE_Unit9,
    // };
    // unitParameterList[UNIT_NO10] = {
    //     ui->c00LE_Unit10, ui->c01LE_Unit10, ui->c02LE_Unit10, ui->c03LE_Unit10, ui->c04LE_Unit10, ui->c05LE_Unit10, ui->c06LE_Unit10, ui->c07LE_Unit10, ui->c08LE_Unit10, ui->c09LE_Unit10,
    //     ui->c10LE_Unit10, ui->c11LE_Unit10, ui->c12LE_Unit10, ui->c13LE_Unit10, ui->c14LE_Unit10, ui->c15LE_Unit10, ui->c16LE_Unit10, ui->c17LE_Unit10, ui->c18LE_Unit10, ui->c19LE_Unit10,
    //     ui->c20LE_Unit10, ui->c21LE_Unit10, ui->c22LE_Unit10, ui->c23LE_Unit10, ui->c24LE_Unit10, ui->c25LE_Unit10, ui->c26LE_Unit10, ui->c27LE_Unit10, ui->c28LE_Unit10, ui->c29LE_Unit10,
    //     ui->c30LE_Unit10, ui->c31LE_Unit10, ui->c32LE_Unit10, ui->c33LE_Unit10, ui->c34LE_Unit10, ui->c35LE_Unit10, ui->c36LE_Unit10, ui->c37LE_Unit10, ui->c38LE_Unit10, ui->c39LE_Unit10,
    //     ui->c40LE_Unit10, ui->c41LE_Unit10, ui->c42LE_Unit10, ui->c43LE_Unit10, ui->c44LE_Unit10, ui->c45LE_Unit10, ui->c46LE_Unit10, ui->c47LE_Unit10, ui->c48LE_Unit10, ui->c49LE_Unit10,
    //     ui->c50LE_Unit10, ui->c51LE_Unit10, ui->c52LE_Unit10, ui->c53LE_Unit10, ui->c54LE_Unit10, ui->c55LE_Unit10, ui->c56LE_Unit10, ui->c57LE_Unit10, ui->c58LE_Unit10, ui->c59LE_Unit10,
    //     ui->c60LE_Unit10, ui->c61LE_Unit10, ui->c62LE_Unit10, ui->c63LE_Unit10, ui->c64LE_Unit10, ui->c65LE_Unit10, ui->c66LE_Unit10, ui->c67LE_Unit10, ui->c68LE_Unit10, ui->c69LE_Unit10,
    //     ui->c70LE_Unit10, ui->c71LE_Unit10, ui->c72LE_Unit10, ui->c73LE_Unit10, ui->c74LE_Unit10, ui->c75LE_Unit10, ui->c76LE_Unit10, ui->c77LE_Unit10, ui->c78LE_Unit10, ui->c79LE_Unit10,
    //     ui->c80LE_Unit10, ui->c81LE_Unit10, ui->c82LE_Unit10, ui->c83LE_Unit10, ui->c84LE_Unit10, ui->c85LE_Unit10, ui->c86LE_Unit10, ui->c87LE_Unit10, ui->c88LE_Unit10, ui->c89LE_Unit10,
    //     ui->c90LE_Unit10, ui->c91LE_Unit10, ui->c92LE_Unit10, ui->c93LE_Unit10, ui->c94LE_Unit10, ui->c95LE_Unit10, ui->c96LE_Unit10, ui->c97LE_Unit10, ui->c98LE_Unit10, ui->c99LE_Unit10,
    // };

    for (int unitIdx = 0; unitIdx < UNIT_COUNT; ++unitIdx) {
        const auto& list = unitParameterList[unitIdx];

        for (int paramIdx = 0; paramIdx < list.size(); ++paramIdx) {
            QLineEdit* le = list[paramIdx];

            // ラムダ式で「どのユニットの何番目か」をキャプチャして渡す
            connect(le, &QLineEdit::editingFinished, [this, unitIdx, paramIdx]() {
                this->onParameterChanged(unitIdx, paramIdx);
            });
        }
    }

    monitorLampUnitList = {
        {ui->InLampLabel_Selected_Unit, ui->OutLampLabel_Selected_Unit, ui->AlmLampLabel_Selected_Unit, ui->ComLampLabel_Selected_Unit, ui->ErrLampLabel_Selected_Unit},
        {ui->InLampLabel_Selected_Unit_2, ui->OutLampLabel_Selected_Unit_2, ui->AlmLampLabel_Selected_Unit_2, ui->ComLampLabel_Selected_Unit_2, ui->ErrLampLabel_Selected_Unit_2},
        {ui->InLampLabel_Selected_Unit_3, ui->OutLampLabel_Selected_Unit_3, ui->AlmLampLabel_Selected_Unit_3, ui->ComLampLabel_Selected_Unit_3, ui->ErrLampLabel_Selected_Unit_3},
        {ui->InLampLabel_Selected_Unit_4, ui->OutLampLabel_Selected_Unit_4, ui->AlmLampLabel_Selected_Unit_4, ui->ComLampLabel_Selected_Unit_4, ui->ErrLampLabel_Selected_Unit_4},
        {ui->InLampLabel_Selected_Unit_5, ui->OutLampLabel_Selected_Unit_5, ui->AlmLampLabel_Selected_Unit_5, ui->ComLampLabel_Selected_Unit_5, ui->ErrLampLabel_Selected_Unit_5},
        {ui->InLampLabel_Selected_Unit_6, ui->OutLampLabel_Selected_Unit_6, ui->AlmLampLabel_Selected_Unit_6, ui->ComLampLabel_Selected_Unit_6, ui->ErrLampLabel_Selected_Unit_6},
        {ui->InLampLabel_Selected_Unit_7, ui->OutLampLabel_Selected_Unit_7, ui->AlmLampLabel_Selected_Unit_7, ui->ComLampLabel_Selected_Unit_7, ui->ErrLampLabel_Selected_Unit_7},
        {ui->InLampLabel_Selected_Unit_8, ui->OutLampLabel_Selected_Unit_8, ui->AlmLampLabel_Selected_Unit_8, ui->ComLampLabel_Selected_Unit_8, ui->ErrLampLabel_Selected_Unit_8},
        {ui->InLampLabel_Selected_Unit_9, ui->OutLampLabel_Selected_Unit_9, ui->AlmLampLabel_Selected_Unit_9, ui->ComLampLabel_Selected_Unit_9, ui->ErrLampLabel_Selected_Unit_9},
        {ui->InLampLabel_Selected_Unit_10, ui->OutLampLabel_Selected_Unit_10, ui->AlmLampLabel_Selected_Unit_10, ui->ComLampLabel_Selected_Unit_10, ui->ErrLampLabel_Selected_Unit_10}
    };

    graphSettingUnitList = {
        {ui->GraphYAxisUpperLE_Unit_1, ui->GraphXAxisUpperLE_Unit_1, ui->SpeciiedValueUpperLE_Unit_1, ui->SpeciiedValueLowerLE_Unit_1},
        {ui->GraphYAxisUpperLE_Unit_2, ui->GraphXAxisUpperLE_Unit_2, ui->SpeciiedValueUpperLE_Unit_2, ui->SpeciiedValueLowerLE_Unit_2},
        {ui->GraphYAxisUpperLE_Unit_3, ui->GraphXAxisUpperLE_Unit_3, ui->SpeciiedValueUpperLE_Unit_3, ui->SpeciiedValueLowerLE_Unit_3},
        {ui->GraphYAxisUpperLE_Unit_4, ui->GraphXAxisUpperLE_Unit_4, ui->SpeciiedValueUpperLE_Unit_4, ui->SpeciiedValueLowerLE_Unit_4},
        {ui->GraphYAxisUpperLE_Unit_5, ui->GraphXAxisUpperLE_Unit_5, ui->SpeciiedValueUpperLE_Unit_5, ui->SpeciiedValueLowerLE_Unit_5},
        {ui->GraphYAxisUpperLE_Unit_6, ui->GraphXAxisUpperLE_Unit_6, ui->SpeciiedValueUpperLE_Unit_6, ui->SpeciiedValueLowerLE_Unit_6},
        {ui->GraphYAxisUpperLE_Unit_7, ui->GraphXAxisUpperLE_Unit_7, ui->SpeciiedValueUpperLE_Unit_7, ui->SpeciiedValueLowerLE_Unit_7},
        {ui->GraphYAxisUpperLE_Unit_8, ui->GraphXAxisUpperLE_Unit_8, ui->SpeciiedValueUpperLE_Unit_8, ui->SpeciiedValueLowerLE_Unit_8},
        {ui->GraphYAxisUpperLE_Unit_9, ui->GraphXAxisUpperLE_Unit_9, ui->SpeciiedValueUpperLE_Unit_9, ui->SpeciiedValueLowerLE_Unit_9},
        {ui->GraphYAxisUpperLE_Unit_10, ui->GraphXAxisUpperLE_Unit_10, ui->SpeciiedValueUpperLE_Unit_10, ui->SpeciiedValueLowerLE_Unit_10},
        {ui->GraphYAxisUpperLE_Unit_All, ui->GraphXAxisUpperLE_Unit_All, ui->SpeciiedValueUpperLE_Unit_All, ui->SpeciiedValueLowerLE_Unit_All}
    };

    solventSupplyUnitList = {
        ui->SolventSupplyTimeLE_Unit_1, ui->SolventSupplyTimeLE_Unit_2, ui->SolventSupplyTimeLE_Unit_3, ui->SolventSupplyTimeLE_Unit_4, ui->SolventSupplyTimeLE_Unit_5,
        ui->SolventSupplyTimeLE_Unit_6, ui->SolventSupplyTimeLE_Unit_7, ui->SolventSupplyTimeLE_Unit_8, ui->SolventSupplyTimeLE_Unit_9, ui->SolventSupplyTimeLE_Unit_10,
        ui->SolventSupplyTimeLE_Unit_All
    };

    monitorSettingCBUnitList = {
        {ui->ViscosityMonitoringCB_Unit, ui->SolventRefillMonitoringCB_Unit, ui->InkRefillMonitoringCB_Unit, ui->SolventSplyShrtgMntrCB_Unit, ui->SolventSplyOverMntrTimeCB_Unit},
        {ui->ViscosityMonitoringCB_Unit_2, ui->SolventRefillMonitoringCB_Unit_2, ui->InkRefillMonitoringCB_Unit_2, ui->SolventSplyShrtgMntrCB_Unit_2, ui->SolventSplyOverMntrTimeCB_Unit_2},
        {ui->ViscosityMonitoringCB_Unit_3, ui->SolventRefillMonitoringCB_Unit_3, ui->InkRefillMonitoringCB_Unit_3, ui->SolventSplyShrtgMntrCB_Unit_3, ui->SolventSplyOverMntrTimeCB_Unit_3},
        {ui->ViscosityMonitoringCB_Unit_4, ui->SolventRefillMonitoringCB_Unit_4, ui->InkRefillMonitoringCB_Unit_4, ui->SolventSplyShrtgMntrCB_Unit_4, ui->SolventSplyOverMntrTimeCB_Unit_4},
        {ui->ViscosityMonitoringCB_Unit_5, ui->SolventRefillMonitoringCB_Unit_5, ui->InkRefillMonitoringCB_Unit_5, ui->SolventSplyShrtgMntrCB_Unit_5, ui->SolventSplyOverMntrTimeCB_Unit_5},
        {ui->ViscosityMonitoringCB_Unit_6, ui->SolventRefillMonitoringCB_Unit_6, ui->InkRefillMonitoringCB_Unit_6, ui->SolventSplyShrtgMntrCB_Unit_6, ui->SolventSplyOverMntrTimeCB_Unit_6},
        {ui->ViscosityMonitoringCB_Unit_7, ui->SolventRefillMonitoringCB_Unit_7, ui->InkRefillMonitoringCB_Unit_7, ui->SolventSplyShrtgMntrCB_Unit_7, ui->SolventSplyOverMntrTimeCB_Unit_7},
        {ui->ViscosityMonitoringCB_Unit_8, ui->SolventRefillMonitoringCB_Unit_8, ui->InkRefillMonitoringCB_Unit_8, ui->SolventSplyShrtgMntrCB_Unit_8, ui->SolventSplyOverMntrTimeCB_Unit_8},
        {ui->ViscosityMonitoringCB_Unit_9, ui->SolventRefillMonitoringCB_Unit_9, ui->InkRefillMonitoringCB_Unit_9, ui->SolventSplyShrtgMntrCB_Unit_9, ui->SolventSplyOverMntrTimeCB_Unit_9},
        {ui->ViscosityMonitoringCB_Unit_10, ui->SolventRefillMonitoringCB_Unit_10, ui->InkRefillMonitoringCB_Unit_10, ui->SolventSplyShrtgMntrCB_Unit_10, ui->SolventSplyOverMntrTimeCB_Unit_10},
        {ui->ViscosityMonitoringCB_Unit_All, ui->SolventRefillMonitoringCB_Unit_All, ui->InkRefillMonitoringCB_Unit_All, ui->SolventSplyShrtgMntrCB_Unit_All, ui->SolventSplyOverMntrTimeCB_Unit_All}
    };
    for (int unit = 0; unit < monitorSettingCBUnitList.size(); ++unit) {
        for (int type = 0; type < monitorSettingCBUnitList[unit].size(); ++type) {
            QCheckBox* cb = monitorSettingCBUnitList[unit][type];
            // connect(cb, &QCheckBox::checkStateChanged, this, [this, unit, type](Qt::CheckState state){
            //             bool checked = (state == Qt::Checked);
            //             this->onMonitorSettingChanged(unit, type, state);
            //         });
            connect(cb, &QCheckBox::clicked, this, [this, unit, type](bool checked) {
                // bool から Qt::CheckState へ変換
                Qt::CheckState state = checked ? Qt::Checked : Qt::Unchecked;
                this->onMonitorSettingChanged(unit, type, state);
            });       }
    }

    monitorSettingLEUnitList = {
        {ui->ViscosityUpperLE_Unit_1, ui->ViscosityLowerLE_Unit_1, ui->SolventSupplyCountLE_Unit_1, ui->PulsationCountLE_Unit_1, ui->SplyShrtgMntrTimeLE_Unit_1, ui->SplyOverMntrTimeLE_Unit_1, ui->SolventSplyOverCntLE_Unit_1},
        {ui->ViscosityUpperLE_Unit_2, ui->ViscosityLowerLE_Unit_2, ui->SolventSupplyCountLE_Unit_2, ui->PulsationCountLE_Unit_2, ui->SplyShrtgMntrTimeLE_Unit_2, ui->SplyOverMntrTimeLE_Unit_2, ui->SolventSplyOverCntLE_Unit_2},
        {ui->ViscosityUpperLE_Unit_3, ui->ViscosityLowerLE_Unit_3, ui->SolventSupplyCountLE_Unit_3, ui->PulsationCountLE_Unit_3, ui->SplyShrtgMntrTimeLE_Unit_3, ui->SplyOverMntrTimeLE_Unit_3, ui->SolventSplyOverCntLE_Unit_3},
        {ui->ViscosityUpperLE_Unit_4, ui->ViscosityLowerLE_Unit_4, ui->SolventSupplyCountLE_Unit_4, ui->PulsationCountLE_Unit_4, ui->SplyShrtgMntrTimeLE_Unit_4, ui->SplyOverMntrTimeLE_Unit_4, ui->SolventSplyOverCntLE_Unit_4},
        {ui->ViscosityUpperLE_Unit_5, ui->ViscosityLowerLE_Unit_5, ui->SolventSupplyCountLE_Unit_5, ui->PulsationCountLE_Unit_5, ui->SplyShrtgMntrTimeLE_Unit_5, ui->SplyOverMntrTimeLE_Unit_5, ui->SolventSplyOverCntLE_Unit_5},
        {ui->ViscosityUpperLE_Unit_6, ui->ViscosityLowerLE_Unit_6, ui->SolventSupplyCountLE_Unit_6, ui->PulsationCountLE_Unit_6, ui->SplyShrtgMntrTimeLE_Unit_6, ui->SplyOverMntrTimeLE_Unit_6, ui->SolventSplyOverCntLE_Unit_6},
        {ui->ViscosityUpperLE_Unit_7, ui->ViscosityLowerLE_Unit_7, ui->SolventSupplyCountLE_Unit_7, ui->PulsationCountLE_Unit_7, ui->SplyShrtgMntrTimeLE_Unit_7, ui->SplyOverMntrTimeLE_Unit_7, ui->SolventSplyOverCntLE_Unit_7},
        {ui->ViscosityUpperLE_Unit_8, ui->ViscosityLowerLE_Unit_8, ui->SolventSupplyCountLE_Unit_8, ui->PulsationCountLE_Unit_8, ui->SplyShrtgMntrTimeLE_Unit_8, ui->SplyOverMntrTimeLE_Unit_8, ui->SolventSplyOverCntLE_Unit_8},
        {ui->ViscosityUpperLE_Unit_9, ui->ViscosityLowerLE_Unit_9, ui->SolventSupplyCountLE_Unit_9, ui->PulsationCountLE_Unit_9, ui->SplyShrtgMntrTimeLE_Unit_9, ui->SplyOverMntrTimeLE_Unit_9, ui->SolventSplyOverCntLE_Unit_9},
        {ui->ViscosityUpperLE_Unit_10, ui->ViscosityLowerLE_Unit_10, ui->SolventSupplyCountLE_Unit_10, ui->PulsationCountLE_Unit_10, ui->SplyShrtgMntrTimeLE_Unit_10, ui->SplyOverMntrTimeLE_Unit_10, ui->SolventSplyOverCntLE_Unit_10},
        {ui->ViscosityUpperLE_Unit_All, ui->ViscosityLowerLE_Unit_All, ui->SolventSupplyCountLE_Unit_All, ui->PulsationCountLE_Unit_All, ui->SplyShrtgMntrTimeLE_Unit_All, ui->SplyOverMntrTimeLE_Unit_All, ui->SolventSplyOverCntLE_Unit_All}
    };

    viscoCalibUnitList = {
        {ui->CalibSpLabel_Unit_1, ui->CalibPulseRateLabel_Unit_1},
        {ui->CalibSpLabel_Unit_2, ui->CalibPulseRateLabel_Unit_2},
        {ui->CalibSpLabel_Unit_3, ui->CalibPulseRateLabel_Unit_3},
        {ui->CalibSpLabel_Unit_4, ui->CalibPulseRateLabel_Unit_4},
        {ui->CalibSpLabel_Unit_5, ui->CalibPulseRateLabel_Unit_5},
        {ui->CalibSpLabel_Unit_6, ui->CalibPulseRateLabel_Unit_6},
        {ui->CalibSpLabel_Unit_7, ui->CalibPulseRateLabel_Unit_7},
        {ui->CalibSpLabel_Unit_8, ui->CalibPulseRateLabel_Unit_8},
        {ui->CalibSpLabel_Unit_9, ui->CalibPulseRateLabel_Unit_9},
        {ui->CalibSpLabel_Unit_10, ui->CalibPulseRateLabel_Unit_10}
    };

    pulseRateUnitList = {
        ui->PulsationRateLabel_Unit, ui->PulsationRateLabel_Unit_2, ui->PulsationRateLabel_Unit_3, ui->PulsationRateLabel_Unit_4, ui->PulsationRateLabel_Unit_5,
        ui->PulsationRateLabel_Unit_6, ui->PulsationRateLabel_Unit_7, ui->PulsationRateLabel_Unit_8, ui->PulsationRateLabel_Unit_9, ui->PulsationRateLabel_Unit_10
    };
}

void MainWindow::initSettingSaveTableView()
{
    qDebug() << "initSettingSaveTableView";
    // --- 1. 基本設定（枠を復活させる） ---
    ui->tableView_SettingSave->setShowGrid(true);
    ui->tableView_SettingSave->setGridStyle(Qt::SolidLine);
    // FrameShapeを StyledPanel に戻して外枠を許可する
    ui->tableView_SettingSave->setFrameShape(QFrame::StyledPanel);
    ui->tableView_SettingSave->setLineWidth(1);

    ui->tableView_SettingSave->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView_SettingSave->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView_SettingSave->verticalHeader()->setVisible(false);
    ui->tableView_SettingSave->setCornerButtonEnabled(false);

    // --- 2. スタイルシートの修正（外枠とヘッダーの整合性） ---
    ui->tableView_SettingSave->setStyleSheet(
        "QTableView {"
        "    background-color: white;"
        "    gridline-color: #c0c0c0;"
        "    border: 2px solid #404040;"
        "    outline: none;"
        "}"
        "QHeaderView::section {"
        "    background-color: #d8dada;"
        "    border: none;"
        "    border-right: 1px solid #c0c0c0;"
        "    border-bottom: 1px solid #c0c0c0;"
        "    padding: 4px;"
        "    font-weight: bold;"
        "    font-size: 30pt;"
        "}"
        /* ★左端のヘッダーセクションだけに左線を付けて外枠と繋げる */
        "QHeaderView::section:horizontal:first {"
        "    border-left: none;"
        "}"
        "QTableView::item {"
        "    font-size: 34pt;"
        "    padding-left: 5px;"
        "    padding-right: 5px;"
        "    border: none;" /* 個別のborderは不要 */
        "}"
        "QTableView::item:selected {"
        "    background-color: #2D828C;"
        "    color: white;"
        "}"
        );

    // --- 3. ヘッダーの微調整（余計なマージンを排除） ---
    ui->tableView_SettingSave->horizontalHeader()->setStyleSheet(
        "QHeaderView {"
        "    border: none;"
        "    border-bottom: 1px solid #c0c0c0;"
        "    margin: 0px;" /* マージンを0にして外枠に密着させる */
        "}"
        "QHeaderView::section {"
        "    font-size: 30pt;"
        "}"
        );

    // --- 4. スクロールバーの設定（右側の枠線を維持） ---
    ui->tableView_SettingSave->verticalScrollBar()->setStyleSheet(
        "QScrollBar:vertical {"
        "    border: 1px solid #c0c0c0;" /* テーブルの枠線と色を合わせる */
        "    background: #e8e8e8;"
        "    width: 40px;"
        "    margin: 0px;"
        "}"
        "QScrollBar::handle:vertical {"
        "    background: #888888;"
        "    min-height: 30px;"
        "    border-radius: 5px;"
        "    margin: 2px;"
        "}"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; }"
        );

    // --- 5. モデル・ヘッダーのロジック設定（残りはそのまま） ---
    ui->tableView_SettingSave->horizontalHeader()->setFixedHeight(80); // フォントに合わせて少し高く

    // 行数はとりあえず0（可変なので後から増やす）
    model = new QStandardItemModel(0, 3);

    // ヘッダー設定（右から：設定名、日付、番号、数）
    model->setHeaderData(0, Qt::Horizontal, "製品名");
    model->setHeaderData(1, Qt::Horizontal, "日付");
    model->setHeaderData(2, Qt::Horizontal, "版数");

    // 1. プロキシモデルを作成
    proxyModel = new QSortFilterProxyModel(this);

    // 2. ソースモデル（元のデータ）をプロキシにセット
    proxyModel->setSourceModel(model); // model は QStandardItemModel

    // 3. どの列を検索対象にするか設定（0列目 = 製品名）
    proxyModel->setFilterKeyColumn(0);

    // 4. 大文字・小文字を区別しない設定（任意）
    proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);

    // 5. ビューには「プロキシモデル」をセットする
    ui->tableView_SettingSave->setModel(proxyModel);

    // 1. 水平ヘッダーを取得
    QHeaderView *header = ui->tableView_SettingSave->horizontalHeader();

    // 2. 各列のリサイズモードを設定
    // 0列目 (製品名): 残りのスペースをすべて使う (Stretch)
    header->setSectionResizeMode(0, QHeaderView::Stretch);

    // // 1列目 (保存日時): 文字列の長さに合わせる (ResizeToContents)
    // header->setSectionResizeMode(1, QHeaderView::ResizeToContents);

    // // 2列目 (版数): 文字列の長さに合わせる (ResizeToContents)
    // header->setSectionResizeMode(2, QHeaderView::ResizeToContents);

    // 最後の列がはみ出さないように調整
    header->setStretchLastSection(false);

    connect(ui->searchProductNameLE, &QLineEdit::textChanged,
            proxyModel, &QSortFilterProxyModel::setFilterFixedString);

    // 表示調整
    ui->tableView_SettingSave->horizontalHeader()->setFixedHeight(60);
    // ui->tableView_SettingSave->resizeColumnsToContents();
    ui->tableView_SettingSave->setSelectionBehavior(QAbstractItemView::SelectRows); // 行単位選択
    ui->tableView_SettingSave->setColumnWidth(0, 520);
    ui->tableView_SettingSave->setColumnWidth(1, 250);
    ui->tableView_SettingSave->setColumnWidth(2, 130);
    ui->tableView_SettingSave->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView_SettingSave->show();
    ui->tableView_SettingSave->verticalHeader()->setDefaultSectionSize(60);


    // ===== 行選択イベント =====
    QObject::connect(ui->tableView_SettingSave->selectionModel(), &QItemSelectionModel::currentRowChanged,
                     [&](const QModelIndex &current, const QModelIndex & ) {
                    if (!current.isValid()) {
                         m_selectedSettingFilePath.clear();
                         return;
                     }
                     // proxyModel → sourceModel に変換（フィルタ時の行ズレ防止）
                     QModelIndex sourceIndex = proxyModel->mapToSource(current);

                     QString productName = model->data(
                         model->index(sourceIndex.row(), 0), Qt::DisplayRole).toString();

                     // 固定ディレクトリ＋製品名でパス確定
                     // m_selectedSettingFilePath =
                     //     QCoreApplication::applicationDirPath() + "/"
                     //     + FILEPATH_SAVEFILE
                     //     + productName
                     //     + ".json"; // 拡張子は実態に合わせて変更
                     m_selectedSettingFilePath =
                         FILEPATH_SAVEFILE
                         + productName
                         + ".json"; // 拡張子は実態に合わせて変更
    });

    loadSaveSettingFile();
}

void MainWindow::loadSaveSettingFile()
{
    qDebug() << "loadSaveSettingFile";
    QDir dir(FILEPATH_LOADSAVEFILE);

    // 1. フォルダが存在しない場合は作成（初回起動対策）
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    // 2. JSONファイルのみを取得し、更新日時が新しい順にソート
    dir.setNameFilters({"*.json"});
    dir.setSorting(QDir::Time);

    QFileInfoList fileList = dir.entryInfoList();

    // テーブルの更新前に一旦中身をクリア
    model->removeRows(0, model->rowCount());

    // 3. 各ファイルを読み込んでテーブルへ追加
    for (const QFileInfo &fileInfo : fileList) {
        ProductData data = loadProductFromJson(fileInfo.absoluteFilePath());

        // 読み込みに成功した場合のみ行を追加
        if (!data.productName.isEmpty()) {
            QStandardItem *nameItem = new QStandardItem(data.productName);
            nameItem->setData(fileInfo.absoluteFilePath(), Qt::UserRole);
            QStandardItem *dateItem = new QStandardItem(data.saveDate);
            dateItem->setTextAlignment(Qt::AlignCenter); // 中央揃えに設定
            QStandardItem *numItem = new QStandardItem(data.printingNumber);
            numItem->setTextAlignment(Qt::AlignCenter); // 中央揃えに設定

            QList<QStandardItem*> row;
            row << nameItem << dateItem << numItem;
            // 既にファイルリストが日付順なので appendRow でOK
            model->appendRow(row);
        }
    }
}

ProductData MainWindow::loadProductFromJson(const QString &filePath)
{
    ProductData data;
    QFile file(filePath);

    // 1. ファイルを開く
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "ファイルを開けませんでした:" << filePath;
        return data; // 空のデータを返す
    }

    // 2. 全データを読み込んでJSONドキュメントに変換
    QByteArray jsonData = file.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(jsonData, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        qDebug() << "JSON解析エラー:" << parseError.errorString();
        return data;
    }

    // 3. ルートオブジェクトの取得
    QJsonObject root = doc.object();

    // 4. ヘッダー情報（テーブル表示に使う項目）を抽出
    if (root.contains("header")) {
        QJsonObject header = root["header"].toObject();
        data.productName = header["productName"].toString();
        data.saveDate    = header["saveDate"].toString();
        data.printingNumber = QString::number(header["printingNumber"].toInt());
    }

    return data;
}

void MainWindow::initGraphSetting()
{
    for (int i = 0; i < maxUnitNum; ++i) {
        QString name = QString("GraphContainer_Unit%1").arg(i + 1);
        viscoGraphList.append(this->findChild<QWidget*>(name));
    }
    timeDataList.resize(maxUnitNum);
    pvValList.resize(maxUnitNum);

    QPen pen(Qt::blue);
    pen.setWidth(2);
    QPen penPV(Qt::darkGreen);
    QPen penSpecified(Qt::red);
    double spVal, yRange;
    QString tmp;
    for(int i = 0; i < maxUnitNum; i++) {
        QWidget *container = viscoGraphList[i];
        QLayout *layout = container->layout();
        if (!layout) {
            layout = new QVBoxLayout(container);
            container->setLayout(layout);
        }
        spValueLabelList[i]->setText("0.0");
        spVal = spValueLabelList[i]->text().toDouble();
        tmp = graphSettingUnitList[i][GRAPH_YRANGE]->text().remove(QChar(0x00B1));
        yRange = tmp.toDouble();
        QCustomPlot *plot = new QCustomPlot(container);
        plot->addGraph();
        plot->graph(0)->setPen(pen);
        plot->xAxis->setRange(0, graphSettingUnitList[i][GRAPH_XRANGE]->text().toDouble());
        plot->yAxis->setRange(spVal - yRange, spVal + yRange);
        //SP値を基準とする線を引く
        QCPItemLine *spline = new QCPItemLine(plot);
        penPV.setStyle(Qt::SolidLine);
        penPV.setWidth(1);
        spline->setPen(penPV);
        spLineList.append(spline);
        auto *xAxis = plot->xAxis;
        spline->start->setCoords(xAxis->range().lower, spValueLabelList[i]->text().toDouble());
        spline->end  ->setCoords(xAxis->range().upper, spValueLabelList[i]->text().toDouble());
        //規定値上限下限の線を引く
        QCPItemLine *upperLine = new QCPItemLine(plot);
        QCPItemLine *lowerLine = new QCPItemLine(plot);
        penSpecified.setStyle(Qt::DashLine);
        penSpecified.setWidth(1);
        upperLine->setPen(penSpecified);
        upperLine->start->setCoords(xAxis->range().lower, spVal + graphSettingUnitList[i][GRAPH_SPECIFIED_UPPER]->text().toDouble());
        upperLine->end->setCoords(xAxis->range().upper, spVal + graphSettingUnitList[i][GRAPH_SPECIFIED_UPPER]->text().toDouble());
        lowerLine->setPen(penSpecified);
        lowerLine->start->setCoords(xAxis->range().lower, spVal - graphSettingUnitList[i][GRAPH_SPECIFIED_LOWER]->text().toDouble());
        lowerLine->end->setCoords(xAxis->range().upper, spVal - graphSettingUnitList[i][GRAPH_SPECIFIED_LOWER]->text().toDouble());
        upperLineList.append(upperLine);
        lowerLineList.append(lowerLine);

        // サンプルデータ
        plot->plotLayout()->setMargins(QMargins(0, 0, 0, 0));
        plot->axisRect()->setAutoMargins(QCP::msNone);
        plot->axisRect()->setMargins(QMargins(0, 0, 0, 0));
        plot->xAxis->setPadding(0);
        plot->yAxis->setPadding(0);
        plot->xAxis->setLabelPadding(0);
        plot->yAxis->setLabelPadding(0);
        plot->xAxis->setVisible(false);
        plot->yAxis->setVisible(false);
        // plot->setMinimumSize(0,0);

        layout->addWidget(plot);
        graphPlots.append(plot);
        graphPlots[i]->replot();
        qDebug() << "plot ptr:" << plot;
        qDebug() << "graphPlots[idx] ptr:" << graphPlots[i];
    }

    //ユニット設定画面
    QLayout *layout_Selected = ui->GraphContainer_Selected_Unit->layout();
    if (!layout_Selected) {
        layout_Selected = new QVBoxLayout(ui->GraphContainer_Selected_Unit);
        ui->GraphContainer_Selected_Unit->setLayout(layout_Selected);
    }
    graphPlots_Selected = new QCustomPlot(ui->GraphContainer_Selected_Unit);
    graphPlots_Selected->addGraph();
    graphPlots_Selected->graph(0)->setPen(pen);
    graphPlots_Selected->xAxis->setLabel("時間（秒）");
    graphPlots_Selected->yAxis->setLabel("現在粘度（秒）");
    QFont font;
    font.setPointSize(16);
    graphPlots_Selected->xAxis->setLabelFont(font);
    graphPlots_Selected->yAxis->setLabelFont(font);
    graphPlots_Selected->xAxis->setTickLabelFont(font);
    graphPlots_Selected->yAxis->setTickLabelFont(font);
    graphPlots_Selected->graph(0)->setScatterStyle(QCPScatterStyle::ssNone);
    graphPlots_Selected->xAxis->setRange(0, graphSettingUnitList[0][GRAPH_XRANGE]->text().toDouble());
    graphPlots_Selected->yAxis->setRange(spVal - yRange, spVal + yRange);
    layout_Selected->addWidget(graphPlots_Selected);
    spLine_Selected = new QCPItemLine(graphPlots_Selected);
    spLine_Selected->setPen(penPV);
    auto *xAxis = graphPlots_Selected->xAxis;
    spLine_Selected->start->setCoords(xAxis->range().lower, spValueLabelList[0]->text().toDouble());
    spLine_Selected->end  ->setCoords(xAxis->range().upper, spValueLabelList[0]->text().toDouble());
    upperLine_Selected = new QCPItemLine(graphPlots_Selected);
    lowerLine_Selected = new QCPItemLine(graphPlots_Selected);
    penSpecified.setStyle(Qt::DashLine);
    penSpecified.setWidth(1);
    upperLine_Selected->setPen(penSpecified);
    upperLine_Selected->start->setCoords(xAxis->range().lower, spVal + graphSettingUnitList[0][GRAPH_SPECIFIED_UPPER]->text().toDouble());
    upperLine_Selected->end  ->setCoords(xAxis->range().upper, spVal + graphSettingUnitList[0][GRAPH_SPECIFIED_UPPER]->text().toDouble());
    lowerLine_Selected->setPen(penSpecified);
    lowerLine_Selected->start->setCoords(xAxis->range().lower, spVal - graphSettingUnitList[0][GRAPH_SPECIFIED_LOWER]->text().toDouble());
    lowerLine_Selected->end  ->setCoords(xAxis->range().upper, spVal - graphSettingUnitList[0][GRAPH_SPECIFIED_LOWER]->text().toDouble());

    //一括設定画面
    QLayout *layout_All = ui->GraphContainer_Selected_All->layout();
    if (!layout_All) {
        layout_All = new QVBoxLayout(ui->GraphContainer_Selected_All);
        ui->GraphContainer_Selected_All->setLayout(layout_All);
    }
    graphPlots_All = new QCustomPlot(ui->GraphContainer_Selected_All);
    graphPlots_All->addGraph();
    graphPlots_All->xAxis->setLabel("時間（秒）");
    graphPlots_All->yAxis->setLabel("現在粘度（秒）");
    graphPlots_All->xAxis->setLabelFont(font);
    graphPlots_All->yAxis->setLabelFont(font);
    graphPlots_All->xAxis->setTickLabelFont(font);
    graphPlots_All->yAxis->setTickLabelFont(font);
    graphPlots_All->graph(0)->setScatterStyle(QCPScatterStyle::ssNone);
    graphPlots_All->xAxis->setRange(0, ui->GraphXAxisUpperLE_Unit_All->text().toDouble());
    spVal = ui->SpValueLabel_Selected_All->text().toDouble();
    tmp = ui->GraphYAxisUpperLE_Unit_All->text().remove(QChar(0x00B1));
    yRange = tmp.toDouble();
    graphPlots_All->yAxis->setRange(spVal - yRange, spVal + yRange);
    layout_All->addWidget(graphPlots_All);
    spLine_All = new QCPItemLine(graphPlots_All);
    spLine_All->setPen(penPV);
    xAxis = graphPlots_All->xAxis;
    spLine_All->start->setCoords(xAxis->range().lower, ui->SpValueLabel_Selected_All->text().toDouble());
    spLine_All->end  ->setCoords(xAxis->range().upper, ui->SpValueLabel_Selected_All->text().toDouble());
    upperLine_All = new QCPItemLine(graphPlots_All);
    lowerLine_All = new QCPItemLine(graphPlots_All);
    upperLine_All->setPen(penSpecified);
    upperLine_All->start->setCoords(xAxis->range().lower, spVal + ui->SpeciiedValueUpperLE_Unit_All->text().toDouble());
    upperLine_All->end  ->setCoords(xAxis->range().upper, spVal + ui->SpeciiedValueUpperLE_Unit_All->text().toDouble());
    lowerLine_All->setPen(penSpecified);
    lowerLine_All->start->setCoords(xAxis->range().lower, spVal - ui->SpeciiedValueLowerLE_Unit_All->text().toDouble());
    lowerLine_All->end  ->setCoords(xAxis->range().upper, spVal - ui->SpeciiedValueLowerLE_Unit_All->text().toDouble());

}

void MainWindow::updateGraphRangeUnitSetting()
{
    double spVal, yRange;
    QString tmp;
    spVal = ui->SpValueLabel_Selected_Unit->text().toDouble();
    tmp = graphSettingUnitList[selectdUnit][GRAPH_YRANGE]->text().remove(QChar(0x00B1));
    yRange = tmp.toDouble();
    graphPlots_Selected->xAxis->setRange(0, graphSettingUnitList[selectdUnit][GRAPH_XRANGE]->text().toDouble());
    graphPlots_Selected->yAxis->setRange(spVal - yRange, spVal + yRange);
    graphPlots_Selected->replot(QCustomPlot::rpQueuedReplot);
    //全体監視画面
    graphPlots[selectdUnit]->xAxis->setRange(0, graphSettingUnitList[selectdUnit][GRAPH_XRANGE]->text().toDouble());
    graphPlots[selectdUnit]->yAxis->setRange(spVal - yRange, spVal + yRange);
    graphPlots[selectdUnit]->replot(QCustomPlot::rpQueuedReplot);

    updateGraphSpLineUnitSetting();
}

void MainWindow::updateGraphRangeAllSetting()
{
    double spVal, yRange;
    QString tmp;
    spVal = ui->SpValueLabel_Selected_All->text().toDouble();
    tmp = graphSettingUnitList[UNIT_ALL][GRAPH_YRANGE]->text().remove(QChar(0x00B1));
    yRange = tmp.toDouble();
    qDebug() << "updateGraphRangeAllSetting" << graphSettingUnitList[UNIT_ALL][GRAPH_XRANGE]->text().toDouble();
    graphPlots_All->xAxis->setRange(0, graphSettingUnitList[UNIT_ALL][GRAPH_XRANGE]->text().toDouble());
    graphPlots_All->yAxis->setRange(spVal - yRange, spVal + yRange);
    updateGraphMonitorringLineAllSetting();
    // graphPlots_All->replot(QCustomPlot::rpQueuedReplot);
}

void MainWindow::updateGraphMonitorringLineUnitSetting()
{
    double spVal = ui->SpValueLabel_Selected_Unit->text().toDouble();
    auto *xAxis = graphPlots_Selected->xAxis;
    upperLine_Selected->start->setCoords(xAxis->range().lower, spVal + graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_UPPER]->text().toDouble());
    upperLine_Selected->end  ->setCoords(xAxis->range().upper, spVal + graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_UPPER]->text().toDouble());
    lowerLine_Selected->start->setCoords(xAxis->range().lower, spVal - graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_LOWER]->text().toDouble());
    lowerLine_Selected->end  ->setCoords(xAxis->range().upper, spVal - graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_LOWER]->text().toDouble());
    graphPlots_Selected->replot(QCustomPlot::rpQueuedReplot);
    //全体監視画面
    upperLineList[selectdUnit]->start->setCoords(xAxis->range().lower, spVal + graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_UPPER]->text().toDouble());
    upperLineList[selectdUnit]->end  ->setCoords(xAxis->range().upper, spVal + graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_UPPER]->text().toDouble());
    lowerLineList[selectdUnit]->start->setCoords(xAxis->range().lower, spVal - graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_LOWER]->text().toDouble());
    lowerLineList[selectdUnit]->end  ->setCoords(xAxis->range().upper, spVal - graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_LOWER]->text().toDouble());
    graphPlots[selectdUnit]->replot(QCustomPlot::rpQueuedReplot);
}

void MainWindow::updateGraphMonitorringLineAllSetting()
{
    double spVal = ui->SpValueLabel_Selected_All->text().toDouble();
    auto *xAxis = graphPlots_All->xAxis;
    spLine_All->start->setCoords(xAxis->range().lower, spVal);
    spLine_All->end  ->setCoords(xAxis->range().upper, spVal);
    upperLine_All->start->setCoords(xAxis->range().lower, spVal + graphSettingUnitList[UNIT_ALL][GRAPH_SPECIFIED_UPPER]->text().toDouble());
    upperLine_All->end  ->setCoords(xAxis->range().upper, spVal + graphSettingUnitList[UNIT_ALL][GRAPH_SPECIFIED_UPPER]->text().toDouble());
    lowerLine_All->start->setCoords(xAxis->range().lower, spVal - graphSettingUnitList[UNIT_ALL][GRAPH_SPECIFIED_LOWER]->text().toDouble());
    lowerLine_All->end  ->setCoords(xAxis->range().upper, spVal - graphSettingUnitList[UNIT_ALL][GRAPH_SPECIFIED_LOWER]->text().toDouble());
    graphPlots_All->replot(QCustomPlot::rpQueuedReplot);

}

void MainWindow::updateGraphSpLineUnitSetting()
{
    double spVal = ui->SpValueLabel_Selected_Unit->text().toDouble();
#if 0
    QString tmp = graphSettingUnitList[selectdUnit][GRAPH_YRANGE]->text().remove(QChar(0x00B1));
    double yRange = tmp.toDouble();
    auto *xAxis = graphPlots_Selected->xAxis;
    spLine_Selected->start->setCoords(xAxis->range().lower, spVal);
    spLine_Selected->end  ->setCoords(xAxis->range().upper, spVal);
    graphPlots_Selected->xAxis->setRange(0, graphSettingUnitList[selectdUnit][GRAPH_XRANGE]->text().toDouble());
    graphPlots_Selected->yAxis->setRange(spVal - yRange, spVal + yRange);
    upperLine_Selected->start->setCoords(xAxis->range().lower, spVal + graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_UPPER]->text().toDouble());
    upperLine_Selected->end  ->setCoords(xAxis->range().upper, spVal + graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_UPPER]->text().toDouble());
    lowerLine_Selected->start->setCoords(xAxis->range().lower, spVal - graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_LOWER]->text().toDouble());
    lowerLine_Selected->end  ->setCoords(xAxis->range().upper, spVal - graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_LOWER]->text().toDouble());
    graphPlots_Selected->replot(QCustomPlot::rpQueuedReplot);
    //全体監視画面
    spLineList[selectdUnit]->start->setCoords(xAxis->range().lower, spVal);
    spLineList[selectdUnit]->end->setCoords(xAxis->range().upper, spVal);
    graphPlots[selectdUnit]->xAxis->setRange(0, graphSettingUnitList[selectdUnit][GRAPH_XRANGE]->text().toDouble());
    graphPlots[selectdUnit]->yAxis->setRange(spVal - yRange, spVal + yRange);
    upperLineList[selectdUnit]->start->setCoords(xAxis->range().lower, spVal + graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_UPPER]->text().toDouble());
    upperLineList[selectdUnit]->end  ->setCoords(xAxis->range().upper, spVal + graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_UPPER]->text().toDouble());
    lowerLineList[selectdUnit]->start->setCoords(xAxis->range().lower, spVal - graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_LOWER]->text().toDouble());
    lowerLineList[selectdUnit]->end  ->setCoords(xAxis->range().upper, spVal - graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_LOWER]->text().toDouble());
    graphPlots[selectdUnit]->replot(QCustomPlot::rpQueuedReplot);
#else
    double yRange = bk_GraphSetting[GRAPH_YRANGE];
    auto *xAxis = graphPlots_Selected->xAxis;
    graphPlots_Selected->xAxis->setRange(0, bk_GraphSetting[GRAPH_XRANGE]);
    graphPlots_Selected->yAxis->setRange(spVal - yRange, spVal + yRange);
    upperLine_Selected->start->setCoords(xAxis->range().lower, spVal + bk_GraphSetting[GRAPH_SPECIFIED_UPPER]);
    upperLine_Selected->end  ->setCoords(xAxis->range().upper, spVal + bk_GraphSetting[GRAPH_SPECIFIED_UPPER]);
    lowerLine_Selected->start->setCoords(xAxis->range().lower, spVal - bk_GraphSetting[GRAPH_SPECIFIED_LOWER]);
    lowerLine_Selected->end  ->setCoords(xAxis->range().upper, spVal - bk_GraphSetting[GRAPH_SPECIFIED_LOWER]);
    spLine_Selected->start->setCoords(xAxis->range().lower, spVal);
    spLine_Selected->end  ->setCoords(xAxis->range().upper, spVal);
    graphPlots_Selected->replot(QCustomPlot::rpQueuedReplot);
    //全体監視画面
    spLineList[selectdUnit]->start->setCoords(xAxis->range().lower, spVal);
    spLineList[selectdUnit]->end->setCoords(xAxis->range().upper, spVal);
    graphPlots[selectdUnit]->xAxis->setRange(0, bk_GraphSetting[GRAPH_XRANGE]);
    graphPlots[selectdUnit]->yAxis->setRange(spVal - yRange, spVal + yRange);
    upperLineList[selectdUnit]->start->setCoords(xAxis->range().lower, spVal + bk_GraphSetting[GRAPH_SPECIFIED_UPPER]);
    upperLineList[selectdUnit]->end  ->setCoords(xAxis->range().upper, spVal + bk_GraphSetting[GRAPH_SPECIFIED_UPPER]);
    lowerLineList[selectdUnit]->start->setCoords(xAxis->range().lower, spVal - bk_GraphSetting[GRAPH_SPECIFIED_LOWER]);
    lowerLineList[selectdUnit]->end  ->setCoords(xAxis->range().upper, spVal - bk_GraphSetting[GRAPH_SPECIFIED_LOWER]);
    graphPlots[selectdUnit]->replot(QCustomPlot::rpQueuedReplot);
    qDebug() << "updateGraphSpLineUnitSetting yaxis" << spVal - yRange << spVal + yRange;
    qDebug() << "setGraphData xaxis" << bk_GraphSetting[GRAPH_XRANGE];
    qDebug() << "setGraphData xaxis lower upper" << xAxis->range().lower << xAxis->range().upper;
#endif
}

void MainWindow::updateGraphSpLineAllSetting()
{
    double spVal = ui->SpValueLabel_Selected_All->text().toDouble();
    QString tmp = graphSettingUnitList[UNIT_ALL][GRAPH_YRANGE]->text().remove(QChar(0x00B1));
    double yRange = tmp.toDouble();
    auto *xAxis = graphPlots_All->xAxis;
    spLine_All->start->setCoords(xAxis->range().lower, spVal);
    spLine_All->end  ->setCoords(xAxis->range().upper, spVal);
    graphPlots_All->xAxis->setRange(0, graphSettingUnitList[UNIT_ALL][GRAPH_XRANGE]->text().toDouble());
    graphPlots_All->yAxis->setRange(spVal - yRange, spVal + yRange);
    upperLine_All->start->setCoords(xAxis->range().lower, spVal + graphSettingUnitList[UNIT_ALL][GRAPH_SPECIFIED_UPPER]->text().toDouble());
    upperLine_All->end  ->setCoords(xAxis->range().upper, spVal + graphSettingUnitList[UNIT_ALL][GRAPH_SPECIFIED_UPPER]->text().toDouble());
    lowerLine_All->start->setCoords(xAxis->range().lower, spVal - graphSettingUnitList[UNIT_ALL][GRAPH_SPECIFIED_LOWER]->text().toDouble());
    lowerLine_All->end  ->setCoords(xAxis->range().upper, spVal - graphSettingUnitList[UNIT_ALL][GRAPH_SPECIFIED_LOWER]->text().toDouble());
    graphPlots_All->replot(QCustomPlot::rpQueuedReplot);
    for(int i = 0; i < sendAllUnitAdrress.size(); ++i) {
        int unitNo = sendAllUnitAdrress[i].unitNo;
        double xLower = graphPlots[unitNo]->xAxis->range().lower;
        double xUpper = graphPlots[unitNo]->xAxis->range().upper;
        double spLower = graphSettingUnitList[unitNo][GRAPH_SPECIFIED_LOWER]->text().toDouble();
        double spUpper = graphSettingUnitList[unitNo][GRAPH_SPECIFIED_UPPER]->text().toDouble();
        spLineList[unitNo]->start->setCoords(xLower, spVal);
        spLineList[unitNo]->end->setCoords(xUpper, spVal);
        graphPlots[unitNo]->xAxis->setRange(0, graphSettingUnitList[unitNo][GRAPH_XRANGE]->text().toDouble());
        graphPlots[unitNo]->yAxis->setRange(spVal - yRange, spVal + yRange);
        upperLineList[unitNo]->start->setCoords(xLower, spVal + spUpper);
        upperLineList[unitNo]->end  ->setCoords(xUpper, spVal + spUpper);
        lowerLineList[unitNo]->start->setCoords(xLower, spVal - spLower);
        lowerLineList[unitNo]->end  ->setCoords(xUpper, spVal - spLower);
        graphPlots[unitNo]->replot(QCustomPlot::rpQueuedReplot);
    }
}

void MainWindow::backupGraphSetting(int unitNo)
{
    qDebug() << "backupGraphSetting unitNo" << unitNo;
    for (int type = 0; type < GRAPHSETTYPE_COUNT; ++type) {
        if(type == GRAPH_YRANGE) {
            QString tmp = graphSettingUnitList[unitNo][GRAPH_YRANGE]->text().remove(QChar(0x00B1));
            bk_GraphSetting[type] = tmp.toDouble();
        }
        else bk_GraphSetting[type] = graphSettingUnitList[unitNo][type]->text().toDouble();
    }
}

void MainWindow::backupDeviceSetting(int unitNo)
{
    qDebug() << "backupDeviceSetting unitNo" << unitNo;
    bk_SolventSupplyTimeSetting = solventSupplyUnitList[unitNo]->text().toDouble();
    for (int type = 0; type < ERRMONITR_COUNT_LE; ++type) {
        bk_MonitoringLESetting[type] = monitorSettingLEUnitList[unitNo][type]->text().toDouble();
    }
    for (int type = 0; type < ERRMONITR_COUNT_CB; ++type) {
        bk_MonitoringCBSetting[type] = monitorSettingCBUnitList[unitNo][type]->isChecked();
    }
}

void MainWindow::cancelGraphSetting(int unitNo)
{
    qDebug() << "cancelGraphSetting unitNo" << unitNo;
    ovrwrtGraphPreventFlag = false;
    //粘度監視上限下限は異常監視設定を参照するため対象外
    for (int type = 0; type < GRAPHSETTYPE_COUNT - 2; ++type) {
        if(type == GRAPH_YRANGE) {
            graphSettingUnitList[unitNo][type]->setText(QChar(0x00B1) + QString::number(bk_GraphSetting[type]));
        }
        else graphSettingUnitList[unitNo][type]->setText(QString::number(bk_GraphSetting[type]));
        // qDebug() << "cancelGraphSetting type" << type;
    }
}

void MainWindow::cancelDeviceSetting(int unitNo)
{
    ovrwrtDevicePreventFlag = false;
    solventSupplyUnitList[unitNo]->setText(QString::number(bk_SolventSupplyTimeSetting));
    for (int type = 0; type < ERRMONITR_COUNT_LE; ++type) {
        if((type == VISCOSITY_UPPER_LE) || (type == VISCOSITY_LOWER_LE)) monitorSettingLEUnitList[unitNo][type]->setText(QString::number(bk_MonitoringLESetting[type], 'f', 1));
        else monitorSettingLEUnitList[unitNo][type]->setText(QString::number(bk_MonitoringLESetting[type]));
        // qDebug() << "cancelDeviceSetting monitorSettingLEUnitList type" << type;
    }
    for (int type = 0; type < ERRMONITR_COUNT_CB; ++type) {
        monitorSettingCBUnitList[unitNo][type]->setChecked(bk_MonitoringCBSetting[type]);
        // qDebug() << "cancelDeviceSetting monitorSettingCBUnitList type" << type;
    }
}

void MainWindow::loadConfig()
{
    qDebug() << "loadConfig";

    QString filePath = QCoreApplication::applicationDirPath() + FILEPATH_CONFIG;
    // QString filePath = FILEPATH_CONFIG;
    QSettings settings(filePath, QSettings::IniFormat);
    distNo = settings.value("DistNo/No", 1).toInt();
    baseUnitNo = distNo - 1;
    comPortNum = settings.value("COMPort/No", "COM3").toString();
    qDebug() << "loadConfig comPortNo" <<  comPortNum;
    maxUnitNum = settings.value("MaxUnitNum/Num", 10).toInt();
    ui->DistributionNoLabel->setText("No." + QString::number(distNo));

    passcord = settings.value("Passcord/No", "000000").toString();
    qDebug() << "Passcord " <<  passcord;

    unitAdrress[UNIT_NO1] = readHexValue(settings, "ChildAdrress/Unit1");
    unitAdrress[UNIT_NO2] = readHexValue(settings, "ChildAdrress/Unit2");
    unitAdrress[UNIT_NO3] = readHexValue(settings, "ChildAdrress/Unit3");
    unitAdrress[UNIT_NO4] = readHexValue(settings, "ChildAdrress/Unit4");
    unitAdrress[UNIT_NO5] = readHexValue(settings, "ChildAdrress/Unit5");
    unitAdrress[UNIT_NO6] = readHexValue(settings, "ChildAdrress/Unit6");
    unitAdrress[UNIT_NO7] = readHexValue(settings, "ChildAdrress/Unit7");
    unitAdrress[UNIT_NO8] = readHexValue(settings, "ChildAdrress/Unit8");
    // unitAdrress[UNIT_NO9] = readHexValue(settings, "ChildAdrress/Unit9");
    // unitAdrress[UNIT_NO10] = readHexValue(settings, "ChildAdrress/Unit10");

    baseAdrress[BASE_NO1] = readHexValue(settings, "BaseAdrress/No1");
    baseAdrress[BASE_NO2] = readHexValue(settings, "BaseAdrress/No2");
}

void MainWindow::loadInitParameter()
{
    qDebug() << "loadInitParameter";
    QString filePath = QCoreApplication::applicationDirPath() + FILEPATH_PARAMETER;
    // QString filePath = FILEPATH_PARAMETER;
    QVector<Parameter> initParameters;
    initParameters = viscoctrl->loadParametersFromJson(filePath);
    for(int i = 0; i < maxUnitNum; i++) {
        for(int j = 0; j < initParameters.size(); j++) {
            unitParameterList[i][j]->setText(QString::number(initParameters[j].defaultValue));
        }
    }
    filePath = QCoreApplication::applicationDirPath() + FILEPATH_SETTINGDEF;
    // filePath = FILEPATH_SETTINGDEF;
    const QMap<QString, SettingDef>& settingUnitParameters = viscoctrl->loadSettingDefFromJson(filePath);
    setSettingUnitPara(settingUnitParameters);

}

void MainWindow::loadBackupInfo()
{
    qDebug() << "loadBackupInfo";

    // QString filePath = QCoreApplication::applicationDirPath() + FILEPATH_BACKUP;
    QString filePath = FILEPATH_BACKUP;
    QSettings settings(filePath, QSettings::IniFormat);
    //振分設定は不整合を防ぐため、親機No1からNo2に送信する
    if(baseUnitNo == BASE_NO1) {
        settings.beginGroup(QString("Distribution"));
        for (int row = 0; row < maxUnitNum; ++row) {
            int distr = settings.value(QString("Unit_%1").arg(row + 1)).toInt();
            for (int col = 0; col < DISTRI_COUNT; ++col) {
                if(distr == col) {
                    distriRadioButtons[row][col]->setChecked(true);
                    distriRadioButtons[row][col]->setStyleSheet(stylesheet_radioButtonOn);
                    if(distr == BASE_NO1) {
                        baseNo1UnitAdrress.append({row, unitAdrress[row]});
                        unitSts.append(char(0));
                        if(baseUnitNo == BASE_NO1) {
                            distriUnitNoList[row]->setStyleSheet(stylesheet_distriUnitNoLabelOn);
                        }
                        else {
                            distriUnitNoList[row]->setStyleSheet(stylesheet_distriUnitNoLabelOff);
                            unitGroupBox[row][0]->hide();
                            unitGroupBox[row][1]->hide();
                            settingUnitNoButtonList[row]->hide();
                        }
                    }
                    else if(distr == BASE_NO2) {
                        baseNo2UnitAdrress.append({row, unitAdrress[row]});
                        unitSts.append(char(1));
                        if(baseUnitNo == BASE_NO2) {
                            distriUnitNoList[row]->setStyleSheet(stylesheet_distriUnitNoLabelOn);
                        }
                        else {
                            distriUnitNoList[row]->setStyleSheet(stylesheet_distriUnitNoLabelOff);
                            unitGroupBox[row][0]->hide();
                            unitGroupBox[row][1]->hide();
                            settingUnitNoButtonList[row]->hide();
                        }
                    }
                    else {
                        unitSts.append(char(2));
                        unitGroupBox[row][0]->hide();
                        unitGroupBox[row][1]->hide();
                        settingUnitNoButtonList[row]->hide();
                        distriUnitNoList[row]->setStyleSheet(stylesheet_distriUnitNoLabelNoUse);
                    }
                }
                else {
                    distriRadioButtons[row][col]->setChecked(false);
                    distriRadioButtons[row][col]->setStyleSheet(stylesheet_radioButtonOff);
                }
            }
        }
        settings.endGroup();
        // 初期状態を反映させるために一回呼ぶ
        on_DistriButtonClicked();
    }
    //一括設定時の送信先ユニットアドレスを更新
    if(baseUnitNo == BASE_NO1) sendAllUnitAdrress = baseNo1UnitAdrress;
    else sendAllUnitAdrress = baseNo2UnitAdrress;
    useUnitAdrress = baseNo1UnitAdrress + baseNo2UnitAdrress;
    for(int i = 0; i < sendAllUnitAdrress.size(); ++i) qDebug() << "sendAllUnitAdrress" << sendAllUnitAdrress[i].unitNo << sendAllUnitAdrress[i].adrress;
    for(int i = 0; i < useUnitAdrress.size(); ++i) qDebug() << "useUnitAdrress" << useUnitAdrress[i].unitNo;

    settings.beginGroup(QString("PrintingColor"));
    for (int i = 0; i < maxUnitNum; ++i) {
        QString color = settings.value(QString("Unit_%1").arg(i + 1)).toString();
        printColorLabelList[i]->setStyleSheet(color);
        reflectColorToUnitNoButton(printColorLabelList[i], color);
    }
    settings.endGroup();

    for (int i = 0; i < maxUnitNum; ++i) {
        settings.beginGroup(QString("UnitGraph_%1").arg(i + 1));
        graphSettingUnitList[i][GRAPH_YRANGE]->setText(settings.value(BACKUP_ITEM_GRAPHY).toString());
        graphSettingUnitList[i][GRAPH_XRANGE]->setText(settings.value(BACKUP_ITEM_GRAPHX).toString());
        settings.endGroup();
        settings.beginGroup(QString("UnitDevice_%1").arg(i + 1));
        monitorSettingCBUnitList[i][VISCOSITY_CB]->setChecked(settings.value(BACKUP_ITEM_VISCCB).toBool());
        monitorSettingCBUnitList[i][SOLVENT_REFILL_CB]->setChecked(settings.value(BACKUP_ITEM_SLVRFLCB).toBool());
        monitorSettingCBUnitList[i][INK_REFILL_CB]->setChecked(settings.value(BACKUP_ITEM_INKRFLCB).toBool());
        monitorSettingCBUnitList[i][SOLVENT_SPLYSHRTG_CB]->setChecked(settings.value(BACKUP_ITEM_SLVSHRTGCB).toBool());
        monitorSettingCBUnitList[i][SOLVENT_SPLYOVER_CB]->setChecked(settings.value(BACKUP_ITEM_SLVOVERCB).toBool());
        settings.endGroup();
    }

    settings.beginGroup(QString("UnitGraph_All"));
    graphSettingUnitList[UNIT_ALL][GRAPH_YRANGE]->setText(settings.value(BACKUP_ITEM_GRAPHY).toString());
    graphSettingUnitList[UNIT_ALL][GRAPH_XRANGE]->setText(settings.value(BACKUP_ITEM_GRAPHX).toString());
    settings.endGroup();
    settings.beginGroup(QString("UnitDevice_All"));
    monitorSettingCBUnitList[UNIT_ALL][VISCOSITY_CB]->setChecked(settings.value(BACKUP_ITEM_VISCCB).toBool());
    monitorSettingCBUnitList[UNIT_ALL][SOLVENT_REFILL_CB]->setChecked(settings.value(BACKUP_ITEM_SLVRFLCB).toBool());
    monitorSettingCBUnitList[UNIT_ALL][INK_REFILL_CB]->setChecked(settings.value(BACKUP_ITEM_INKRFLCB).toBool());
    monitorSettingCBUnitList[UNIT_ALL][SOLVENT_SPLYSHRTG_CB]->setChecked(settings.value(BACKUP_ITEM_SLVSHRTGCB).toBool());
    monitorSettingCBUnitList[UNIT_ALL][SOLVENT_SPLYOVER_CB]->setChecked(settings.value(BACKUP_ITEM_SLVOVERCB).toBool());
    settings.endGroup();

}

void MainWindow::saveBackupInfo()
{
    // QString filePath = QCoreApplication::applicationDirPath() + FILEPATH_BACKUP;
    QString filePath = FILEPATH_BACKUP;
    QSettings settings(filePath, QSettings::IniFormat);

    settings.beginGroup(QString("Distribution"));
    for (int row = 0; row < maxUnitNum; ++row) {
        QString unit = QString("Unit_%1").arg(row + 1);
        for (int col = 0; col < DISTRI_COUNT; ++col) {
            if(distriRadioButtons[row][col]->isChecked()) {
                settings.setValue(unit, col);
                break;
            }
        }
    }
    settings.endGroup();

    settings.beginGroup(QString("PrintingColor"));
    for (int i = 0; i < maxUnitNum; ++i) {
        QString unit = QString("Unit_%1").arg(i + 1);
        QString color = printColorLabelList[i]->styleSheet();
        settings.setValue(unit, color);
    }
    settings.endGroup();

    // for (int i = 0; i < maxUnitNum; ++i) {
    //     settings.beginGroup(QString("Unit_%1").arg(i + 1));
    //     graphSettingUnitList[i][GRAPH_YRANGE]->setText(settings.value(BACKUP_ITEM_GRAPHY).toString());
    //     graphSettingUnitList[i][GRAPH_XRANGE]->setText(settings.value(BACKUP_ITEM_GRAPHX).toString());
    //     monitorSettingCBUnitList[i][VISCOSITY_CB]->setChecked(settings.value(BACKUP_ITEM_VISCCB).toBool());
    //     monitorSettingCBUnitList[i][SOLVENT_REFILL_CB]->setChecked(settings.value(BACKUP_ITEM_SLVRFLCB).toBool());
    //     monitorSettingCBUnitList[i][INK_REFILL_CB]->setChecked(settings.value(BACKUP_ITEM_INKRFLCB).toBool());
    //     monitorSettingCBUnitList[i][SOLVENT_SPLYSHRTG_CB]->setChecked(settings.value(BACKUP_ITEM_SLVSHRTGCB).toBool());
    //     monitorSettingCBUnitList[i][SOLVENT_SPLYOVER_CB]->setChecked(settings.value(BACKUP_ITEM_SLVOVERCB).toBool());
    //     settings.endGroup();
    // }

    // settings.beginGroup(QString("Unit_All"));
    // graphSettingUnitList[UNIT_ALL][GRAPH_YRANGE]->setText(settings.value(BACKUP_ITEM_GRAPHY).toString());
    // graphSettingUnitList[UNIT_ALL][GRAPH_XRANGE]->setText(settings.value(BACKUP_ITEM_GRAPHX).toString());
    // monitorSettingCBUnitList[UNIT_ALL][VISCOSITY_CB]->setChecked(settings.value(BACKUP_ITEM_VISCCB).toBool());
    // monitorSettingCBUnitList[UNIT_ALL][SOLVENT_REFILL_CB]->setChecked(settings.value(BACKUP_ITEM_SLVRFLCB).toBool());
    // monitorSettingCBUnitList[UNIT_ALL][INK_REFILL_CB]->setChecked(settings.value(BACKUP_ITEM_INKRFLCB).toBool());
    // monitorSettingCBUnitList[UNIT_ALL][SOLVENT_SPLYSHRTG_CB]->setChecked(settings.value(BACKUP_ITEM_SLVSHRTGCB).toBool());
    // monitorSettingCBUnitList[UNIT_ALL][SOLVENT_SPLYOVER_CB]->setChecked(settings.value(BACKUP_ITEM_SLVOVERCB).toBool());
    // settings.endGroup();

}

void MainWindow::saveDistrInfo()
{
    // QString filePath = QCoreApplication::applicationDirPath() + FILEPATH_BACKUP;
    QString filePath = FILEPATH_BACKUP;
    QSettings settings(filePath, QSettings::IniFormat);

    settings.beginGroup(QString("Distribution"));
    for (int row = 0; row < maxUnitNum; ++row) {
        QString unit = QString("Unit_%1").arg(row + 1);
        for (int col = 0; col < DISTRI_COUNT; ++col) {
            if(distriRadioButtons[row][col]->isChecked()) {
                settings.setValue(unit, col);
                break;
            }
        }
    }
    settings.endGroup();

    settings.beginGroup(QString("PrintingColor"));
    for (int i = 0; i < maxUnitNum; ++i) {
        QString unit = QString("Unit_%1").arg(i + 1);
        QString color = printColorLabelList[i]->styleSheet();
        settings.setValue(unit, color);
    }
    settings.endGroup();

}

void MainWindow::saveGraphInfo(int unitNo)
{
    qDebug() << "saveGraphInfo unitNo" << unitNo;

    // QString filePath = QCoreApplication::applicationDirPath() + FILEPATH_BACKUP;
    QString filePath = FILEPATH_BACKUP;
    QString groupName;
    QSettings settings(filePath, QSettings::IniFormat);
    int idx;

    if(unitNo < UNIT_COUNT) {
        groupName = QString("UnitGraph_%1").arg(unitNo + 1);
        idx = unitNo;
        settings.beginGroup(groupName);
        settings.setValue(BACKUP_ITEM_GRAPHY, graphSettingUnitList[idx][GRAPH_YRANGE]->text());
        settings.setValue(BACKUP_ITEM_GRAPHX, graphSettingUnitList[idx][GRAPH_XRANGE]->text());
        settings.endGroup();
    }
    else {
        groupName = QString("UnitGraph_All");
        idx = UNIT_ALL;
        settings.beginGroup(groupName);
        settings.setValue(BACKUP_ITEM_GRAPHY, graphSettingUnitList[idx][GRAPH_YRANGE]->text());
        settings.setValue(BACKUP_ITEM_GRAPHX, graphSettingUnitList[idx][GRAPH_XRANGE]->text());
        settings.endGroup();
        for(int i = 0; i < sendAllUnitAdrress.size(); ++i) {
            idx = sendAllUnitAdrress[i].unitNo;
            qDebug() << "saveGraphInfo Unit_All unitNo" << idx << graphSettingUnitList[idx][GRAPH_YRANGE]->text();
            groupName = QString("UnitGraph_%1").arg(idx + 1);
            settings.beginGroup(groupName);
            settings.setValue(BACKUP_ITEM_GRAPHY, graphSettingUnitList[idx][GRAPH_YRANGE]->text());
            settings.setValue(BACKUP_ITEM_GRAPHX, graphSettingUnitList[idx][GRAPH_XRANGE]->text());
            settings.endGroup();
        }
    }
}

void MainWindow::saveDeviceInfo(int unitNo)
{
    qDebug() << "saveDeviceInfo unitNo" << unitNo;

    // QString filePath = QCoreApplication::applicationDirPath() + FILEPATH_BACKUP;
    QString filePath = FILEPATH_BACKUP;
    QString groupName;
    QSettings settings(filePath, QSettings::IniFormat);
    int idx;

    if(unitNo < UNIT_COUNT) {
        groupName = QString("UnitDevice_%1").arg(unitNo + 1);
        idx = unitNo;
        settings.beginGroup(groupName);
        settings.setValue(BACKUP_ITEM_VISCCB, monitorSettingCBUnitList[idx][VISCOSITY_CB]->isChecked());
        settings.setValue(BACKUP_ITEM_SLVRFLCB, monitorSettingCBUnitList[idx][SOLVENT_REFILL_CB]->isChecked());
        settings.setValue(BACKUP_ITEM_INKRFLCB, monitorSettingCBUnitList[idx][INK_REFILL_CB]->isChecked());
        settings.setValue(BACKUP_ITEM_SLVSHRTGCB, monitorSettingCBUnitList[idx][SOLVENT_SPLYSHRTG_CB]->isChecked());
        settings.setValue(BACKUP_ITEM_SLVOVERCB, monitorSettingCBUnitList[idx][SOLVENT_SPLYOVER_CB]->isChecked());
        settings.endGroup();
    }
    else {
        groupName = QString("UnitDevice_All");
        settings.beginGroup(groupName);
        settings.setValue(BACKUP_ITEM_VISCCB, monitorSettingCBUnitList[UNIT_ALL][VISCOSITY_CB]->isChecked());
        settings.setValue(BACKUP_ITEM_SLVRFLCB, monitorSettingCBUnitList[UNIT_ALL][SOLVENT_REFILL_CB]->isChecked());
        settings.setValue(BACKUP_ITEM_INKRFLCB, monitorSettingCBUnitList[UNIT_ALL][INK_REFILL_CB]->isChecked());
        settings.setValue(BACKUP_ITEM_SLVSHRTGCB, monitorSettingCBUnitList[UNIT_ALL][SOLVENT_SPLYSHRTG_CB]->isChecked());
        settings.setValue(BACKUP_ITEM_SLVOVERCB, monitorSettingCBUnitList[UNIT_ALL][SOLVENT_SPLYOVER_CB]->isChecked());
        settings.endGroup();
        for(int i = 0; i < sendAllUnitAdrress.size(); ++i) {
            idx = sendAllUnitAdrress[i].unitNo;
            groupName = QString("UnitDevice_%1").arg(idx + 1);
            settings.beginGroup(groupName);
            settings.setValue(BACKUP_ITEM_VISCCB, monitorSettingCBUnitList[idx][VISCOSITY_CB]->isChecked());
            settings.setValue(BACKUP_ITEM_SLVRFLCB, monitorSettingCBUnitList[idx][SOLVENT_REFILL_CB]->isChecked());
            settings.setValue(BACKUP_ITEM_INKRFLCB, monitorSettingCBUnitList[idx][INK_REFILL_CB]->isChecked());
            settings.setValue(BACKUP_ITEM_SLVSHRTGCB, monitorSettingCBUnitList[idx][SOLVENT_SPLYSHRTG_CB]->isChecked());
            settings.setValue(BACKUP_ITEM_SLVOVERCB, monitorSettingCBUnitList[idx][SOLVENT_SPLYOVER_CB]->isChecked());
            settings.endGroup();
        }
    }
}

quint64 MainWindow::readHexValue(QSettings &settings, const QString &key)
{
    QString val = settings.value(key).toString();
    bool ok = false;
    quint64 result = val.toULongLong(&ok, 16);
    if (!ok) qWarning() << "Failed to parse hex value for key:" << key << val;
    return result;
}

void MainWindow::handleKeyboardVisibility(bool visible)
{
    // qDebug() << "handleKeyboardVisibility" << visible;
#if 0
    if (originalY == -1) originalY = y(); // 初期位置記録
    QWidget *focus = QApplication::focusWidget();
    if (!focus)
        return;

    QRect screen = QGuiApplication::primaryScreen()->geometry();

    if (visible) {
        // フォーカスウィジェットの下端を取得
        QPoint bottomPos = focus->mapToGlobal(focus->rect().bottomLeft());
        int keyboardHeight = screen.height() / 2; // おおよそのキーボード高さ

        // キーボードと重なっている？
        if (bottomPos.y() > screen.height() - keyboardHeight) {
            int dy = bottomPos.y() - (screen.height() - keyboardHeight);
            move(x(), y() - dy - 50); // 少し上へ（20px余裕）
        }
    } else {
        // 元の位置に戻す
        move(x(), originalY);
    }
#else
    // 非表示なら元に戻す
    if (!visible) {
        if (originalY != -1) {
            move(x(), originalY);
            // originalY = -1; // 何度も出し入れする場合、リセットするかは仕様次第
        }
        return;
    }

    // --- ここから表示時の処理 ---

    // 初期位置を記憶
    if (originalY == -1) {
        originalY = y();
    }

    QWidget *focus = QApplication::focusWidget();
    if (!focus) {
        qDebug() << "Focus widget is NULL!"; // デバッグ用
        return;
    }

    // 正確なキーボード領域を取得
    QRect keyRect = qApp->inputMethod()->keyboardRectangle().toRect();

    // まだキーボード高さが取得できない（0の場合）は、画面半分と仮定するフォールバック
    int keyboardTopY;
    if (keyRect.isValid() && keyRect.height() > 0) {
        keyboardTopY = keyRect.top();
    } else {
        keyboardTopY = QGuiApplication::primaryScreen()->geometry().height() / 2;
    }

    // ウィジェットの下端（スクリーン絶対座標）
    QPoint bottomPos = focus->mapToGlobal(focus->rect().bottomLeft());

    // qDebug() << "Widget Bottom:" << bottomPos.y()
    //          << " Keyboard Top:" << keyboardTopY;

    // 重なっているか判定 (ウィジェットの下端が、キーボードの上端より下にあるか)
    if (bottomPos.y() > keyboardTopY) {
        // 隠れている分 + マージン(10px) だけ上にズラス
        int overlap = bottomPos.y() - keyboardTopY;
        int dy = overlap + 10;

        // qDebug() << "Moving UP by:" << dy;

        // 現在位置から移動（originalY基準ではなく、現在地から引くほうが安全な場合が多い）
        move(x(), y() - dy);
    } else {
        // qDebug() << "No overlap detected.";
    }
#endif
}

void MainWindow::disableUnitNo()
{
    qDebug() << "disableUnitNo";
    for(int i = 0; i < UNIT_COUNT; i++) {
        if(i > (maxUnitNum - 1)) {
            unitGroupBox[i][0]->hide();
            unitGroupBox[i][1]->hide();
            unitGroupBox[i][2]->hide();
            settingUnitNoButtonList[i]->hide();
            distriUnitNoList[i]->hide();
        }
    }
}

void MainWindow::startReadAllParameter()
{
    qDebug() << "startReadAllParameter";
    etRead.start();
    sendReadTargetUnit = 0;
    resendReadCount = 0;
    if(useUnitAdrress.size() != 0) {
        sendReadAllParameter();
        readAllParaTimer->start(TIME_READ_ALLPARA);
    }
}

void MainWindow::nextReadAllParameter()
{
    if(sendReadTargetUnit < useUnitAdrress.size() - 1) {
        sendReadTargetUnit++;
        qDebug() << "nextReadAllParameter UnitNo" << sendReadTargetUnit;
        resendReadCount = 0;
        sendReadAllParameter();
    }
    else {
        qDebug() << "nextReadAllParameter end";
        sendReadTargetUnit = 0;
    }
}

void MainWindow::sendReadAllParameter()
{
    int frmSize;
    //READコマンド
    const unsigned char *cmd  = viscoctrl->getCmdReadAllParameter();
    frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, useUnitAdrress[sendReadTargetUnit].adrress, cmd, CMDSIZE_READALLPARA);
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
    qDebug() << "sendReadAllParameter sendReadTargetUnit" << useUnitAdrress[sendReadTargetUnit].adrress << sendByteArray.toHex();
    trySendSerialData(AllRead, sendByteArray);
}

void MainWindow::resendReadAllParameter()
{
    if(resendReadCount < CMD_RESEND_COUNT - 1) {
        qDebug() << "resendReadAllParameter Count" << resendReadCount;
        resendReadCount++;
        sendReadAllParameter();
    }
    else {
        qDebug() << "resendReadAllParameter Count Over";
        nextReadAllParameter();
    }
}

void MainWindow::receiveAllParameter(const int idx, const QByteArray &data)
{
    for(int i = 0; i < ALL_PARAMETER_NUM; i++) {
        allPara[idx][i] = convertCharToInt(data.mid(i * DATA_PARAMETER_SIZE));
        // qDebug() << "receiveAllParameter" << allPara[idx][i];
        //システム画面の内部パラメータに反映
        unitParameterList[idx][i]->setText(QString::number(allPara[idx][i]));
    }
    //現在粘度PV
    double pvVal = (float)allPara[idx][PARA_ADRS_PV] / 10;
    double spVal = (float)allPara[idx][PARA_ADRS_SP] / 10;
    pvValueLabelList[idx]->setText(QString::number(pvVal, 'f', 1));
    setGraphData(idx, pvVal, spVal);
    //設定粘度SP
    spValueLabelList[idx]->setText(QString::number((float)allPara[idx][PARA_ADRS_SP] / 10, 'f', 1));
    // updateGraphSpLineUnitSetting();

    qDebug() << "receiveAllParameter time:" << etRead.elapsed() << "unitNo:" << idx + 1;

    if(idx == selectdUnit) {
        ui->PvValueLabel_Selected_Unit->setText(pvValueLabelList[idx]->text());
        ui->SpValueLabel_Selected_Unit->setText(spValueLabelList[idx]->text());
    }
    //脈動数
    pulseRateUnitList[idx]->setText(QString::number(allPara[idx][PARA_ADRS_PLS]));
    //校正情報
    viscoCalibUnitList[idx][CAL_SP]->setText(QString::number(allPara[idx][PARA_ADRS_CALSP]));
    viscoCalibUnitList[idx][CAL_PLS]->setText(QString::number(allPara[idx][PARA_ADRS_CALPLS]));
    //IN（ポンプ）ランプ
    if(allPara[idx][PARA_ADRS_IN] == 0) {
        inLampLabelList[idx]->setStyleSheet(stylesheet_LedNone);
        monitorLampUnitList[idx][IN_LAMP]->setStyleSheet(stylesheet_LedNone);
    }
    else {
        inLampLabelList[idx]->setStyleSheet(stylesheet_LedOk);
        monitorLampUnitList[idx][IN_LAMP]->setStyleSheet(stylesheet_LedOk);
    }
    //OUT（溶剤供給）ランプ
    if(allPara[idx][PARA_ADRS_OUT] == 0) {
        outLampLabelList[idx]->setStyleSheet(stylesheet_LedNone);
        monitorLampUnitList[idx][OUT_LAMP]->setStyleSheet(stylesheet_LedNone);
    }
    else {
        outLampLabelList[idx]->setStyleSheet(stylesheet_LedOk);
        monitorLampUnitList[idx][OUT_LAMP]->setStyleSheet(stylesheet_LedOk);
    }
    //ALM（粘度監視）ランプ
    // qDebug() << "receiveAllParameter PARA_ADRS_MNTR_PV_VALID idx" << idx << allPara[idx][PARA_ADRS_MNTR_PV_VALID] <<  ovrwrtDevicePreventFlag;
    if(ovrwrtDevicePreventFlag == false) {
        if(allPara[idx][PARA_ADRS_MNTR_PV_VALID] == 0) {
            almLampLabelList[idx]->setStyleSheet(stylesheet_LedNone);
            monitorLampUnitList[idx][ALM_LAMP]->setStyleSheet(stylesheet_LedNone);
        }
        else {
            almLampLabelList[idx]->setStyleSheet(stylesheet_LedOk);
            monitorLampUnitList[idx][ALM_LAMP]->setStyleSheet(stylesheet_LedOk);
        }
    }
    //COM（状態監視）ランプ
    if(allPara[idx][PARA_ADRS_COM] == 0) {
        comLampLabelList[idx]->setStyleSheet(stylesheet_LedNone);
        monitorLampUnitList[idx][COMM_LAMP]->setStyleSheet(stylesheet_LedNone);
    }
    else {
        comLampLabelList[idx]->setStyleSheet(stylesheet_LedNg);
        monitorLampUnitList[idx][COMM_LAMP]->setStyleSheet(stylesheet_LedNg);
    }
    //校正時SP
    viscoCalibUnitList[idx][0]->setText(QString::number((float)allPara[idx][PARA_ADRS_CALSP] / 10, 'f', 1));
    //校正時脈動数
    viscoCalibUnitList[idx][1]->setText(QString::number(allPara[idx][PARA_ADRS_CALPLS]));

    //パラメータ入力中は読み出した値は反映しない
    if(ovrwrtDevicePreventFlag == false) {
        //溶剤供給量
        monitorSettingCBUnitList[idx][VISCOSITY_CB]->setChecked(allPara[idx][PARA_ADRS_MNTR_PV_VALID]);
        //溶剤供給量
        solventSupplyUnitList[idx]->setText(QString::number(allPara[idx][PARA_ADRS_SLVSPPLY]));
        //粘度上限
        monitorSettingLEUnitList[idx][VISCOSITY_UPPER_LE]->setText(QString::number((float)allPara[idx][PARA_ADRS_MNTR_PV_UPPER] / 10, 'f', 1));
        graphSettingUnitList[idx][GRAPH_SPECIFIED_UPPER]->setText(monitorSettingLEUnitList[idx][VISCOSITY_UPPER_LE]->text());
        //粘度下限
        monitorSettingLEUnitList[idx][VISCOSITY_LOWER_LE]->setText(QString::number((float)allPara[idx][PARA_ADRS_MNTR_PV_LOWER] / 10, 'f', 1));
        graphSettingUnitList[idx][GRAPH_SPECIFIED_LOWER]->setText(monitorSettingLEUnitList[idx][VISCOSITY_LOWER_LE]->text());
        //溶剤補充監視溶剤供給回数
        monitorSettingLEUnitList[idx][SOLVENT_REFILL_LE]->setText(QString::number(allPara[idx][PARA_ADRS_MNTR_CNT_SLVRFLL]));
        //インキ補充監視脈動回数
        monitorSettingLEUnitList[idx][INK_REFILL_LE]->setText(QString::number(allPara[idx][PARA_ADRS_MNTR_CNT_PLS]));
        //溶剤供給不足監視時間
        monitorSettingLEUnitList[idx][SOLVENT_SPLYSHRTG_LE]->setText(QString::number(allPara[idx][PARA_ADRS_MNTR_TIME_SLVSHRT]));
        //溶剤供給過剰監視時間
        monitorSettingLEUnitList[idx][SOLVENT_SPLYOVER_LE]->setText(QString::number(allPara[idx][PARA_ADRS_MNTR_TIME_SLVOVER]));
        //溶剤供給過剰監視溶剤供給回数
        monitorSettingLEUnitList[idx][SOLVENT_SPLYOVER_REFILL_LE]->setText(QString::number(allPara[idx][PARA_ADRS_MNTR_CNT_SLVOVER]));
    }
    //異常監視ランプに反映
    applyMonitorLamp(idx);

    //ポンプ停止ボタンの状態
    if(idx == selectdUnit){
        if(allPara[idx][PARA_ADRS_PUMPSTOP] == 0) ui->StopBtn_Unit->setStyleSheet(stylesheet_BtnActive);
        else ui->StopBtn_Unit->setStyleSheet(stylesheet_BtnNormal);
    }
}

void MainWindow::sendAllparameterHeadToBaseNo2(const QByteArray &data, int size)
{
    QByteArray tmp;
    tmp.append(CMD_STX_OPE_GW);
    int unitNo = useUnitAdrress[sendReadTargetUnit].unitNo + 1;
    tmp.append(QByteArray::number(unitNo).rightJustified(2, '0'));
    tmp.append("00");   //OK
    tmp.append(data, size);
    int frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, baseAdrress[BASE_NO2],
                                             reinterpret_cast<const unsigned char*>(tmp.constData()),
                                             tmp.size());
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
    qDebug() << "sendAllparameterHeadToBaseNo2";
    trySendSerialData(ReadGW, sendByteArray);
}

void MainWindow::sendAllparameterMidEndToBaseNo2(const QByteArray &data, int size)
{
    QByteArray tmp;
    tmp.append(data, size);
    int frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, baseAdrress[BASE_NO2],
                                             reinterpret_cast<const unsigned char*>(tmp.constData()),
                                             tmp.size());
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
//    qDebug() << "sendAllparameterMidEndToBaseNo2";
    trySendSerialData(ReadGW, sendByteArray);
}

void MainWindow::nextAllWrite()
{
    CmdType type;
    int frmSize;
    sendWriteTargetUnit++;
    qDebug() << "nextAllWrite sendWriteTargetUnit" << sendWriteTargetUnit << sendAllUnitAdrress[sendWriteTargetUnit].adrress;
    if(baseUnitNo == BASE_NO1) {
        frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, sendAllUnitAdrress[sendWriteTargetUnit].adrress,
                                             writeAllCmd, writeAllCmdSize);
        type = AllWrite;
    }
    else {
        int unitNo = sendAllUnitAdrress[sendWriteTargetUnit].unitNo + 1;
        QByteArray tmp;
        type = cmdQueue.head();
        switch (type) {
        case AllSpWrite:
            tmp = viscoctrl->getCmdSetSpValue(unitNo, allSpVal);
            break;
        case AllPumpStopWrite:
            tmp = viscoctrl->getCmdPumpStop(unitNo);
            break;
        case AllDeviceWrite:
            tmp = viscoctrl->getCmdSetUnitSettings(baseUnitNo, unitNo, solventSupplyUnitList,
                                                   monitorSettingCBUnitList, monitorSettingLEUnitList, true);
            break;
        // case AllSettingWrite:
        //     break;
        default:
            return;
            break;
        }
        frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, baseAdrress[BASE_NO1],
                                             reinterpret_cast<const unsigned char*>(tmp.constData()),
                                             tmp.size());
        clearWaitState();
    }
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
    trySendSerialData(type, sendByteArray);
}

int MainWindow::convertCharToInt(const QByteArray &data)
{
    if (data.size() < 3) {
        // データ不足の場合は 0 を返す（必要に応じてエラー処理に変更可）
        return -1;
    }
    // qDebug() << "convertCharToInt" << data[0] << data[1] << data[2];

    // FVC番号が格納されている1番目と2番目のバイトを文字列に変換
    QString str = {};
    str.append(static_cast<char>(data[0]));
    str.append(static_cast<char>(data[1]));
    str.append(static_cast<char>(data[2]));

    return str.toInt();
}

void MainWindow::showSettingSpValue(bool all)
{
    SettingSpValue *dlg = new SettingSpValue(this);
    connect(dlg, &SettingSpValue::setNewSpValueSignal, this, &MainWindow::setNewSpValueSlot);
    connect(this, &MainWindow::setCurrentSpValueSignal, dlg, &SettingSpValue::setCurrentSpValueSlot);

    QString sp;
    if(all == true) {
        qDebug() << "showSettingSpValue all";
        sp = ALL_SP_VALUE;
    }
    else {
        qDebug() << "showSettingSpValue unit" << selectdUnit;
        sp = spValueLabelList[selectdUnit]->text();
    }
    sp.remove('.');
    QByteArray spData = sp.toUtf8();
    emit setCurrentSpValueSignal(spData);
    dlg->setAttribute(Qt::WA_DeleteOnClose); // 閉じたら自動削除
    dlg->setWindowModality(Qt::WindowModal); // 親だけ操作不可
    dlg->show();
}

void MainWindow::sendSerialData(QByteArray &data)
{
    qDebug() << "sendSerialData commState:" << commState << data.toHex();

    // for(int i = 0; i < cmdQueue.size(); i++) {
    //     qDebug() << "sendSerialData cmdQueue data:" << cmdQueue.at(i);
    // }

    if(commState == Idle) {
       QByteArray nextData;
       qDebug() << "sendSerialData cmdQueue.head()" << cmdQueue.head() << "cmdQueue.size" << cmdQueue.size();
       //親機No2ロスト検出した場合は、キューに溜まっているPinとPingOK時に送信予定だったコマンドを破棄する
       //親機No2ロスト中でも、先頭ユニットに対しては必ず生存確認を行う
       qDebug() << "生存確認有無" << cmdQueue.head() << baseNo2LostFlag << sendReadTargetUnit;
        if((cmdQueue.head() == PingSend) && (baseNo2LostFlag == true) && (sendReadTargetUnit != 0)) {
            clearWaitState();
            clearWaitState();
            qDebug() << "Pingコマンド削除" << cmdQueue.head();
            //親機No2への読み出しパラメータのコマンドが溜まっているため、全て削除する
            for(int i = cmdQueue.head(); i > 0;) {
                if(cmdQueue.head() == PingSend) {
                    clearWaitState();
                    clearWaitState();
                    qDebug() << "Pingコマンド削除 next" << i;
                    i -= 2;
                }
                else i -= 1;
            }
            if(sendQueue.empty()) {
                qDebug() << "next sendQueue.empty";
                return;
            }
            else {
                qDebug() << "next sendQueue.head()" << sendQueue.head();
                nextData = sendQueue.head();
            }
        }
        else nextData = data;
        QMetaObject::invokeMethod(serialworker, "sendData",
                              Qt::QueuedConnection,
                              Q_ARG(QByteArray, nextData));
        //ResponseGWの場合はレスポンスはないため、次の送信処理に移行する
        if((cmdQueue.head() == OpeDistri) || (cmdQueue.head() == ResponseGW) ||
                (cmdQueue.head() == ReadGW) || (cmdQueue.head() == PingRes)) {
            cmdQueue.dequeue();
            sendQueue.dequeue();
            QTimer::singleShot(10, this, [this]() {
                nextSendSerialData();
            });
        }
        else {
            //コマンド種別に応じて受信待ちタイマを起動
            switch (cmdQueue.head()) {
            case UnitWrite:
            case AllWrite:
            case WriteGW:
            case AllSpWrite:
            case AllPumpStopWrite:
            case AllDeviceWrite:
            case AllSettingWrite:
                qDebug() << "書き込み待ちタイマ起動;";
                if(baseUnitNo == BASE_NO1) waitWriteResTimer->start(TIME_WAIT_WRITERES);
                else  waitWriteResTimer->start(TIME_WAIT_WRITERES + TIME_EXTND_WRITERES);
                etWriteGW.start();
                break;
            case AllRead:
                qDebug() << "読み出し待ちタイマ起動";
                waitReadParaResTimer->start(TIME_WAIT_READRES);
                etRead.restart();
                break;
            case PingSend:
                qDebug() << "Ping待ちタイマ起動";
                etPing.restart();
                waitPingResTimer->start(TIME_WAIT_PINGRES);
                break;
            default:
                break;
            }
            commState = WaitingResp;
        }
    }
    else qDebug() << "sendSerialData end commState:" << commState;
}

void MainWindow::trySendSerialData(CmdType type, QByteArray &data)
{
    //親機No2に送信する場合は事前に生存確認を行う
    if(baseUnitNo == BASE_NO1) {
        if(type == ReadGW) {
            QByteArray pingData = sendPing();
            cmdQueue.enqueue(PingSend);
            sendQueue.enqueue(pingData);
        }
    }
    cmdQueue.enqueue(type);
    sendQueue.enqueue(data);
    QByteArray nextData = sendQueue.head();
    sendSerialData(nextData);
}

void MainWindow::retrySendSerialData()
{
    QByteArray data = sendQueue.head();
    sendSerialData(data);
}

void MainWindow::nextSendSerialData()
{
    if(!sendQueue.isEmpty()) {
 //       qDebug() << "Cmd nextSendSerialData sendQueue.head()" << sendQueue.head();
        QByteArray data = sendQueue.head();
        sendSerialData(data);
    }
    else qDebug() << "Cmd Empty";
}

void MainWindow::setGraphData(int unitNo, double pvVal, double spVal)
{
#if 0
    //    int idx = useUnitAdrress[sendReadTargetUnit].unitNo;
    int idx = unitNo;
    //X軸更新
    double x = graphPlots[idx]->xAxis->range().upper;
    qDebug() << "setGraphData 0 uniNo:" << idx << "time" << timeData << val << x;
    while (!timeDataList[idx].isEmpty() && timeDataList[idx].first() < timeData - x) {
        // qDebug() << "while" << timeDataList.first() << timeData << x;
        timeDataList[idx].removeFirst();
        pvValList[idx].removeFirst();
    }
    timeDataList[idx].append(timeData);
    timeData += TIME_READ_ALLPARA / 1000;
    QVector<double> xElapsed;
    xElapsed.reserve(timeDataList[idx].size());
    for (double t : timeDataList[idx]) {
        xElapsed.append(timeData - t);
        // qDebug() << "setGraphData 3" << timeData << t;
    }
    //Y軸更新
    pvValList[idx].append(val);
    graphPlots[idx]->graph(0)->setData(xElapsed, pvValList[idx]);
    qDebug() << "setGraphData 1" << "unitNo:" << idx + 1 << timeDataList[idx].size() << xElapsed;
    qDebug() << "setGraphData 2" << "unitNo:" << idx + 1 << pvValList[idx].size() << pvValList[idx];
    // graphPlots[sendReadTargetUnit]->xAxis->setRange(0, bk_GraphSetting[GRAPH_XRANGE]);
    graphPlots[idx]->replot(QCustomPlot::rpQueuedReplot);

    if(selectdUnit == idx) {
        graphPlots_Selected->graph(0)->setData(xElapsed, pvValList[idx]);
        // graphPlots_Selected->xAxis->setRange(0, bk_GraphSetting[GRAPH_XRANGE]);
        graphPlots_Selected->replot(QCustomPlot::rpQueuedReplot);
    }
#else
    qDebug() << "setGraphData << unitNo << pvVal << spVal" << unitNo << pvVal << spVal;

    int idx = unitNo;
    //読み出したSP値に応じて、グラフの基準線を再描画する
    double yRange, xRange;
    auto *xAxis = graphPlots[idx]->xAxis;
    //グラフ設定値編集中は、バックアップ値で描画する
    if(ovrwrtGraphPreventFlag == false) {
        QString tmp = graphSettingUnitList[idx][GRAPH_YRANGE]->text().remove(QChar(0x00B1));
        yRange = tmp.toDouble();
        xRange = graphSettingUnitList[idx][GRAPH_XRANGE]->text().toDouble();
        graphPlots[idx]->xAxis->setRange(0, xRange);
        graphPlots[idx]->yAxis->setRange(spVal - yRange, spVal + yRange);
        upperLineList[idx]->start->setCoords(xAxis->range().lower, spVal + graphSettingUnitList[idx][GRAPH_SPECIFIED_UPPER]->text().toDouble());
        upperLineList[idx]->end  ->setCoords(xAxis->range().upper, spVal + graphSettingUnitList[idx][GRAPH_SPECIFIED_UPPER]->text().toDouble());
        lowerLineList[idx]->start->setCoords(xAxis->range().lower, spVal - graphSettingUnitList[idx][GRAPH_SPECIFIED_LOWER]->text().toDouble());
        lowerLineList[idx]->end  ->setCoords(xAxis->range().upper, spVal - graphSettingUnitList[idx][GRAPH_SPECIFIED_LOWER]->text().toDouble());
        spLineList[idx]->start->setCoords(xAxis->range().lower, spVal);
        spLineList[idx]->end->setCoords(xAxis->range().upper, spVal);
        qDebug() << "setGraphData 11111111111111111111l" << xAxis->range().lower << xAxis->range().upper
                 << graphSettingUnitList[idx][GRAPH_SPECIFIED_UPPER]->text().toDouble()
                 << graphSettingUnitList[idx][GRAPH_SPECIFIED_LOWER]->text().toDouble();
        qDebug() << "setGraphData aaaaaaaaaaaaaaaaaaaaaa" << yRange << xRange
                 << graphSettingUnitList[idx][GRAPH_SPECIFIED_UPPER]->text().toDouble()
                 << graphSettingUnitList[idx][GRAPH_SPECIFIED_LOWER]->text().toDouble();
    }
    else {
        if(idx == selectdUnit) {
            yRange = bk_GraphSetting[GRAPH_YRANGE];
            xRange = bk_GraphSetting[GRAPH_XRANGE];
            graphPlots[idx]->xAxis->setRange(0, xRange);
            graphPlots[idx]->yAxis->setRange(spVal - yRange, spVal + yRange);
            spLineList[idx]->start->setCoords(xAxis->range().lower, spVal);
            spLineList[idx]->end->setCoords(xAxis->range().upper, spVal);
            upperLineList[idx]->start->setCoords(xAxis->range().lower, spVal + bk_GraphSetting[GRAPH_SPECIFIED_UPPER]);
            upperLineList[idx]->end  ->setCoords(xAxis->range().upper, spVal + bk_GraphSetting[GRAPH_SPECIFIED_UPPER]);
            lowerLineList[idx]->start->setCoords(xAxis->range().lower, spVal - bk_GraphSetting[GRAPH_SPECIFIED_LOWER]);
            lowerLineList[idx]->end  ->setCoords(xAxis->range().upper, spVal - bk_GraphSetting[GRAPH_SPECIFIED_LOWER]);
            qDebug() << "setGraphData 2222222222222222222222222222" << yRange << xRange << graphSettingUnitList[idx][GRAPH_SPECIFIED_UPPER]->text().toDouble() << graphSettingUnitList[idx][GRAPH_SPECIFIED_LOWER]->text().toDouble();
        }
        else {
            QString tmp = graphSettingUnitList[idx][GRAPH_YRANGE]->text().remove(QChar(0x00B1));
            yRange = tmp.toDouble();
            xRange = graphSettingUnitList[idx][GRAPH_XRANGE]->text().toDouble();
            graphPlots[idx]->xAxis->setRange(0, xRange);
            graphPlots[idx]->yAxis->setRange(spVal - yRange, spVal + yRange);
            spLineList[idx]->start->setCoords(xAxis->range().lower, spVal);
            spLineList[idx]->end->setCoords(xAxis->range().upper, spVal);
            upperLineList[idx]->start->setCoords(xAxis->range().lower, spVal + graphSettingUnitList[idx][GRAPH_SPECIFIED_UPPER]->text().toDouble());
            upperLineList[idx]->end  ->setCoords(xAxis->range().upper, spVal + graphSettingUnitList[idx][GRAPH_SPECIFIED_UPPER]->text().toDouble());
            lowerLineList[idx]->start->setCoords(xAxis->range().lower, spVal - graphSettingUnitList[idx][GRAPH_SPECIFIED_LOWER]->text().toDouble());
            lowerLineList[idx]->end  ->setCoords(xAxis->range().upper, spVal - graphSettingUnitList[idx][GRAPH_SPECIFIED_LOWER]->text().toDouble());
            qDebug() << "setGraphData 333333333333333333333333333333" << yRange << xRange << graphSettingUnitList[idx][GRAPH_SPECIFIED_UPPER]->text().toDouble() << graphSettingUnitList[idx][GRAPH_SPECIFIED_LOWER]->text().toDouble();
        }
    }
    graphPlots[idx]->replot(QCustomPlot::rpQueuedReplot);
    qDebug() << "setGraphData yaxis" << spVal - yRange << spVal + yRange;
    qDebug() << "setGraphData xaxis" << xRange;
    qDebug() << "setGraphData xaxis lower upper" << xAxis->range().lower << xAxis->range().upper;

    // 安全チェック：リストの範囲外なら何もしない
    if (idx < 0 || idx >= graphPlots.size()) {
        qDebug() << "Invalid unitNo:" << unitNo << " (graphPlots size:" << graphPlots.size() << ")";
        return;
    }

    double xRangeMax = graphPlots[idx]->xAxis->range().upper;
    double stepTime = TIME_READ_ALLPARA / 1000.0;
    int maxDataCount = qRound(xRangeMax / stepTime) + 1;

    // 1. 最新のY値を「先頭」に追加（最新が index 0 になる）
    pvValList[idx].prepend(pvVal);

    // 2. 最大数を超えたら「末尾（一番古いデータ）」を消す
    while (pvValList[idx].size() > maxDataCount) {
        pvValList[idx].removeLast();
    }

    // 3. X座標の生成（常に最新の index 0 が X=0）
    QVector<double> xCoords;
    xCoords.reserve(pvValList[idx].size());
    for (int i = 0; i < pvValList[idx].size(); ++i) {
        xCoords.append(i * stepTime);
    }

    // 4. データ反映
    graphPlots[idx]->graph(0)->setData(xCoords, pvValList[idx]);
    graphPlots[idx]->replot(QCustomPlot::rpQueuedReplot);

    // 選択画面の同期
    if (selectdUnit == idx) {
        graphPlots_Selected->graph(0)->setData(xCoords, pvValList[idx]);
        graphPlots_Selected->replot(QCustomPlot::rpQueuedReplot);
    }
#endif
}

void MainWindow::setSettingUnitPara(const QMap<QString, SettingDef> &para)
{
    QRegularExpression re(R"((\w+)_Unit_(\d+|All))");

    for (auto *le : findChildren<QLineEdit*>()) {
        auto m = re.match(le->objectName());
        // qDebug() << "setSettingUnitPara" << le->objectName();
        if (!m.hasMatch()) continue;
        // qDebug() << "hasMatch" << le->objectName();

        QString key = m.captured(1);
        QString unitSuffix = m.captured(2); // "1", "2", "All" など文字列で取得

        if (!para.contains(key)) continue;

        const auto &def = para[key];

        le->setProperty("paramKey", key);
        le->setProperty("unitSuffix", unitSuffix);
        le->setProperty("type", def.type);
        le->setProperty("min", def.min);
        le->setProperty("max", def.max);
        le->setProperty("showSign", def.showSign);
        if(def.showSign == true) le->setText(QChar(0x00B1) + def.def.toString());
        else if(def.type == "double") le->setText(QString::number(def.def.toDouble() , 'f' , 1));
        else le->setText(def.def.toString());
        //初期値を「前回値」として保存
        le->setProperty("lastValue", le->text());

        connect(le, &QLineEdit::editingFinished, this, &MainWindow::onSettingUnitLineEditEditingFinished);
    }
}

void MainWindow::updateDistriUnitSts(const QByteArray &data)
{
    qDebug() << "updateDistriUnitSts" << data;
    for(int i = 0; i < data.size() -1; i++) {
        qDebug() << "updateDistriUnitSts" << data[i];
        if(data[i] == 0) {
            distriRadioButtons[i][0]->setChecked(true);
            distriRadioButtons[i][0]->setStyleSheet(stylesheet_radioButtonOn);
            distriRadioButtons[i][1]->setChecked(false);
            distriRadioButtons[i][1]->setStyleSheet(stylesheet_radioButtonOff);
            distriRadioButtons[i][2]->setChecked(false);
            distriRadioButtons[i][2]->setStyleSheet(stylesheet_radioButtonOff);
            if(baseUnitNo == BASE_NO1) {
                distriUnitNoList[i]->setStyleSheet(stylesheet_distriUnitNoLabelOn);
                unitGroupBox[i][0]->show();
                unitGroupBox[i][1]->show();
                settingUnitNoButtonList[i]->show();
            }
            else {
                distriUnitNoList[i]->setStyleSheet(stylesheet_distriUnitNoLabelOff);
                unitGroupBox[i][0]->hide();
                unitGroupBox[i][1]->hide();
                settingUnitNoButtonList[i]->hide();
            }
        }
        else if(data[i] == 1) {
            distriRadioButtons[i][0]->setChecked(false);
            distriRadioButtons[i][0]->setStyleSheet(stylesheet_radioButtonOff);
            distriRadioButtons[i][1]->setChecked(true);
            distriRadioButtons[i][1]->setStyleSheet(stylesheet_radioButtonOn);
            distriRadioButtons[i][2]->setChecked(false);
            distriRadioButtons[i][2]->setStyleSheet(stylesheet_radioButtonOff);
            if(baseUnitNo == BASE_NO2) {
                distriUnitNoList[i]->setStyleSheet(stylesheet_distriUnitNoLabelOn);
                unitGroupBox[i][0]->show();
                unitGroupBox[i][1]->show();
                settingUnitNoButtonList[i]->show();
            }
            else {
                distriUnitNoList[i]->setStyleSheet(stylesheet_distriUnitNoLabelOff);
                unitGroupBox[i][0]->hide();
                unitGroupBox[i][1]->hide();
                settingUnitNoButtonList[i]->hide();
            }
        }
        else if(data[i] == 2) {
            distriRadioButtons[i][0]->setChecked(false);
            distriRadioButtons[i][0]->setStyleSheet(stylesheet_radioButtonOff);
            distriRadioButtons[i][1]->setChecked(false);
            distriRadioButtons[i][1]->setStyleSheet(stylesheet_radioButtonOff);
            distriRadioButtons[i][2]->setChecked(true);
            distriRadioButtons[i][2]->setStyleSheet(stylesheet_radioButtonOn);
            unitGroupBox[i][0]->hide();
            unitGroupBox[i][1]->hide();
            settingUnitNoButtonList[i]->hide();
            distriUnitNoList[i]->setStyleSheet(stylesheet_distriUnitNoLabelNoUse);
        }
        else if(static_cast<uchar>(data[i]) == CMD_DISTRI_ETX) {
            qDebug() << "break";
            break;
        }
        else {}
    }
}

void MainWindow::updateSendUnitAdrress()
{
    bk_unitSts = unitSts;

    //一括設定時の送信先ユニットアドレスを更新
    if(baseUnitNo == BASE_NO1) sendAllUnitAdrress = baseNo1UnitAdrress;
    else sendAllUnitAdrress = baseNo2UnitAdrress;
    useUnitAdrress = baseNo1UnitAdrress + baseNo2UnitAdrress;

}

void MainWindow::addTableEntry(const QString &name, const QString &date, const QString &num)
{
    // 各アイテムを作成
    QStandardItem *nameItem = new QStandardItem(name);
    QStandardItem *dateItem = new QStandardItem(date);
    QStandardItem *verItem  = new QStandardItem(num);

    // 2列目と3列目を中央揃えに設定
    dateItem->setTextAlignment(Qt::AlignCenter);
    verItem->setTextAlignment(Qt::AlignCenter);

    // リストにまとめてモデルに追加
    QList<QStandardItem*> row;
    row << nameItem << dateItem << verItem;
    model->insertRow(0, row);
}

bool MainWindow::isValidDistriPattern(const std::vector<int> &states)
{
    int transitions = 0;
    int lastValidState = -1;

    for (int s : states) {
        // 未使用(2)は透明扱いなのでスキップ
        if (s == DISTRI_NOUSE) continue;

        if (lastValidState != -1) {
            // 値が変わった場合 (No1->No2 または No2->No1)
            if (s != lastValidState) {
                transitions++;
            }
        }
        lastValidState = s;
    }

    // 切り替わりが1回以下ならOK (不可逆の片道通行ルール)
    return transitions <= 1;
}

void MainWindow::updateSpAllToUnit()
{
    QString spAll = ui->SpValueLabel_Selected_All->text();
    for(int i = 0; i < sendAllUnitAdrress.size(); ++i) {
        int unitNo = sendAllUnitAdrress[i].unitNo;
        spValueLabelList[unitNo]->setText(spAll);
    }
}

void MainWindow::updateGraphAllToUnit()
{
    for(int i = 0; i < maxUnitNum; ++i) {
        //各ユニット画面のX,Y軸を反映
        for (int type = 0; type <= GRAPH_XRANGE; ++type) {
            graphSettingUnitList[i][type]->setText(graphSettingUnitList[UNIT_ALL][type]->text());
            qDebug() << "updateGraphAllToUnit unitNo" << i << graphSettingUnitList[i][type]->text();
        }
        //全体監視画面の各ユニットのグラフに反映
        double spVal;
        spVal = spValueLabelList[i]->text().toDouble();
        QString tmp = graphSettingUnitList[i][GRAPH_YRANGE]->text().remove(QChar(0x00B1));
        double yRange = tmp.toDouble();
        graphPlots[i]->xAxis->setRange(0, graphSettingUnitList[i][GRAPH_XRANGE]->text().toDouble());
        graphPlots[i]->yAxis->setRange(spVal - yRange, spVal + yRange);
        auto *xAxis = graphPlots[i]->xAxis;
        qDebug() << "updateGraphAllToUnit" << i << xAxis->range().upper;
        spLineList[i]->start->setCoords(xAxis->range().lower, spVal);
        spLineList[i]->end->setCoords(xAxis->range().upper, spVal);
        upperLineList[i]->start->setCoords(xAxis->range().lower, spVal + graphSettingUnitList[i][GRAPH_SPECIFIED_UPPER]->text().toDouble());
        upperLineList[i]->end  ->setCoords(xAxis->range().upper, spVal + graphSettingUnitList[i][GRAPH_SPECIFIED_UPPER]->text().toDouble());
        lowerLineList[i]->start->setCoords(xAxis->range().lower, spVal - graphSettingUnitList[i][GRAPH_SPECIFIED_LOWER]->text().toDouble());
        lowerLineList[i]->end  ->setCoords(xAxis->range().upper, spVal - graphSettingUnitList[i][GRAPH_SPECIFIED_LOWER]->text().toDouble());
        graphPlots[i]->replot(QCustomPlot::rpQueuedReplot);
    }
}

void MainWindow::updateSettingAllToUnit()
{
    for(int i = 0; i < sendAllUnitAdrress.size(); ++i) {
        int unitNo = sendAllUnitAdrress[i].unitNo;
        solventSupplyUnitList[unitNo]->setText(solventSupplyUnitList[UNIT_ALL]->text());
        for (int type = 0; type < ERRMONITR_COUNT_LE; ++type) {
            monitorSettingLEUnitList[unitNo][type]->setText(monitorSettingLEUnitList[UNIT_ALL][type]->text());
            // qDebug() << "cancelDeviceSetting monitorSettingLEUnitList type" << type;
            if(type == GRAPH_SPECIFIED_UPPER) graphSettingUnitList[i][type]->setText(monitorSettingLEUnitList[UNIT_ALL][VISCOSITY_UPPER_LE]->text());
            else if(type == GRAPH_SPECIFIED_LOWER) graphSettingUnitList[i][type]->setText(monitorSettingLEUnitList[UNIT_ALL][VISCOSITY_LOWER_LE]->text());
        }
        for (int type = 0; type < ERRMONITR_COUNT_CB; ++type) {
            // qDebug() << "updateSettingAllToUnit ERRMONITR_COUNT_CB" << unitNo << monitorSettingCBUnitList[UNIT_ALL][type]->isChecked();
            monitorSettingCBUnitList[unitNo][type]->setChecked(monitorSettingCBUnitList[UNIT_ALL][type]->isChecked());
            // qDebug() << "cancelDeviceSetting monitorSettingCBUnitList type" << type;
        }
    }
}

void MainWindow::inputPasscode(int type)
{
    // 1. ダイアログの作成（ポインタで生成し、閉じたら削除するように設定）
    QDialog *dialog = new QDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowModality(Qt::WindowModal);
    dialog->setWindowTitle("認証");

    dialog->setStyleSheet(
        "QDialog { background-color: #f0f0f0; }"
        "QLabel { font-size: 24px; color: #333; }"
        "QLineEdit { font-size: 30px; padding: 10px; border: 2px solid #ccc; border-radius: 5px; }"
        "QPushButton { font-size: 24px; padding: 15px; background-color: #0078d7; color: white; border: none; border-radius: 5px; }"
        "QPushButton:pressed { background-color: #005a9e; }"
        );

    QVBoxLayout *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(30, 30, 30, 30); // 周囲に余裕を持たせる
    layout->setSpacing(20);

    QLabel *label = new QLabel("パスコード(6桁)を入力", dialog);
    layout->addWidget(label, 0, Qt::AlignCenter);

    QLineEdit *lineEdit = new QLineEdit(dialog);
    lineEdit->setEchoMode(QLineEdit::Password);
    lineEdit->setInputMethodHints(Qt::ImhDigitsOnly | Qt::ImhHiddenText);
    lineEdit->setAlignment(Qt::AlignCenter);      // テキストをセンター表示
    lineEdit->setMaxLength(6);                    // 【最大6桁制限】
    layout->addWidget(lineEdit);

    QPushButton *okButton = new QPushButton("決定", dialog);
    layout->addWidget(okButton);

    // ダイアログ自体のサイズを大きく設定
    dialog->setFixedSize(400, 300);

    // --- 2. 表示位置を「画面上部」に設定（テンキー被り対策） ---
    // 画面中央ではなく、上から少し下げた位置に配置します
    QScreen *screen = QGuiApplication::primaryScreen();

    QRect screenGeometry = screen->geometry();
    int x = (screenGeometry.width() - dialog->width()) / 2;
    int y = 50; // 画面上端から50pxの位置（テンキーに被らないように）
    dialog->move(x, y);

    const auto screens = QGuiApplication::screens();

    // セカンドディスプレイがあるか？
    if (screens.size() >= 2) {
        QScreen *secondScreen = screens.at(1);
        // セカンド画面の左上に移動
        QRect geom = secondScreen->geometry();
        dialog->move(geom.topLeft());
    }

    // 2. ラムダ式で照合ロジックを記述
    connect(okButton, &QPushButton::clicked, dialog, [=]() {
        QString userInput = lineEdit->text();

        // config.ini 読み込み
        // QSettings settings(QCoreApplication::applicationDirPath() + FILEPATH_CONFIG, QSettings::IniFormat);
        QSettings settings(FILEPATH_CONFIG, QSettings::IniFormat);
        QString correctPass = settings.value("Passcord/No", "").toString();
        qDebug() << "inputPasscode" << type << userInput << correctPass;
        if (userInput == correctPass) {
            if(type == 0) {
                ui->stackedWidget_System_Main->setCurrentIndex(1);
            }
            else if(type == 1) {
                ui->stackedWidget_System_Sub->setCurrentIndex(1);
            }
            dialog->accept();
        } else {
            QMessageBox::warning(dialog, "失敗", "パスコードが正しくありません。");
            lineEdit->clear();
            lineEdit->setFocus();
        }
    });

    // 3. 表示された後にフォーカスを当てる（少し遅らせるのがコツ）
    dialog->show();
    QTimer::singleShot(100, lineEdit, [=]() {
        lineEdit->setFocus();
        // 仮想キーボードを強制的に開く
        QGuiApplication::inputMethod()->show();
    });
}

bool MainWindow::saveDataToFile(const QString &filePath, const QString &productName)
{
    QFile file(filePath);

    // 書き込みモードで開く
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qDebug() << "ファイルを開けませんでした:" << filePath << file.errorString();
        return false;
    }

    // 1. ヘッダー部分の作成
    QJsonObject headerObj;
    headerObj["productName"] = productName;
    QString date = QDateTime::currentDateTime().toString("yyyy-MM-dd");
    headerObj["saveDate"] = date;
    int printingNum = sendAllUnitAdrress.size();
    headerObj["printingNumber"]  = printingNum;

    // 2. ユニットリスト（配列）の作成
    QJsonArray unitArray;
    for(int i = 0; i < printingNum; ++i) {
        QJsonObject unitObj;
        int unitNo = sendAllUnitAdrress[i].unitNo;
        unitObj[BACKUP_ITEM_SP] = spValueLabelList[unitNo]->text();
        unitObj[BACKUP_ITEM_UNITNO] = unitNo;
        unitObj[BACKUP_ITEM_GRAPHY] = graphSettingUnitList[unitNo][GRAPH_YRANGE]->text();
        unitObj[BACKUP_ITEM_GRAPHX] = graphSettingUnitList[unitNo][GRAPH_XRANGE]->text();
        unitObj[BACKUP_ITEM_SLVSPLYTIME] = solventSupplyUnitList[unitNo]->text();
        unitObj[BACKUP_ITEM_VISCCB] =  monitorSettingCBUnitList[unitNo][VISCOSITY_CB]->isChecked();
        unitObj[BACKUP_ITEM_SLVRFLCB] =  monitorSettingCBUnitList[unitNo][SOLVENT_REFILL_CB]->isChecked();
        unitObj[BACKUP_ITEM_INKRFLCB] =  monitorSettingCBUnitList[unitNo][INK_REFILL_CB]->isChecked();
        unitObj[BACKUP_ITEM_SLVSHRTGCB] =  monitorSettingCBUnitList[unitNo][SOLVENT_SPLYSHRTG_CB]->isChecked();
        unitObj[BACKUP_ITEM_SLVOVERCB] =  monitorSettingCBUnitList[unitNo][SOLVENT_SPLYOVER_CB]->isChecked();
        unitObj[BACKUP_ITEM_VISCUPPER] =  monitorSettingLEUnitList[unitNo][VISCOSITY_UPPER_LE]->text();
        unitObj[BACKUP_ITEM_VISCLOWER] =  monitorSettingLEUnitList[unitNo][VISCOSITY_LOWER_LE]->text();
        unitObj[BACKUP_ITEM_SLVRFLCNT] =  monitorSettingLEUnitList[unitNo][SOLVENT_REFILL_LE]->text();
        unitObj[BACKUP_ITEM_INKRFLCNT] =  monitorSettingLEUnitList[unitNo][INK_REFILL_LE]->text();
        unitObj[BACKUP_ITEM_SLVSHRTTIME] =  monitorSettingLEUnitList[unitNo][SOLVENT_SPLYSHRTG_LE]->text();
        unitObj[BACKUP_ITEM_SLVOVERTIME] =  monitorSettingLEUnitList[unitNo][SOLVENT_SPLYOVER_LE]->text();
        unitObj[BACKUP_ITEM_SLVSPLYCNT] =  monitorSettingLEUnitList[unitNo][SOLVENT_SPLYOVER_REFILL_LE]->text();
        unitArray.append(unitObj);
    }

    // 3. ルートオブジェクトにまとめる
    QJsonObject root;
    root["header"] = headerObj;
    root["units"] = unitArray;

    // 4. ファイル書き出し
    QJsonDocument doc(root);
    file.write(doc.toJson());
    file.close();

    // ★ 同名エントリが既に存在する場合は削除してから追加
    for (int i = model->rowCount() - 1; i >= 0; --i) {
        if (model->item(i, 0)->text() == productName) {
            model->removeRow(i);
            break; // 製品名はユニークな前提
        }
    }

    addTableEntry(productName, date, QString::number(printingNum));

    // ★ 行選択を解除
    ui->tableView_SettingSave->clearSelection();
    ui->tableView_SettingSave->setCurrentIndex(QModelIndex());

    return true;
}

void MainWindow::clearWaitState()
{
    commState = Idle;
    if(!sendQueue.empty()) {
        sendQueue.dequeue();
        cmdQueue.dequeue();
    }
}

void MainWindow::determineGraphUnitSetting()
{
    ovrwrtGraphPreventFlag = false;
    backupGraphSetting(selectdUnit);
    updateGraphSpLineUnitSetting();
//    updateGraphRangeUnitSetting();
    saveGraphInfo(selectdUnit);
}

void MainWindow::determineGraphAllSetting()
{
    ovrwrtGraphPreventFlag = false;
    updateGraphRangeAllSetting();
    backupGraphSetting(UNIT_ALL);
    updateGraphAllToUnit();
    saveGraphInfo(UNIT_ALL);
}

void MainWindow::determineDeviceUnitSetting(bool all)
{
    ovrwrtDevicePreventFlag = false;

    //粘度監視上限/下限をグラフ設定に反映
    graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_UPPER]->setText(monitorSettingLEUnitList[selectdUnit][VISCOSITY_UPPER_LE]->text());
    graphSettingUnitList[selectdUnit][GRAPH_SPECIFIED_LOWER]->setText(monitorSettingLEUnitList[selectdUnit][VISCOSITY_LOWER_LE]->text());
    updateGraphMonitorringLineUnitSetting();

    //粘コンに確定したパラメータを送信
    sendDeviceSettingUnitCmd(all);

    //バックアップ
    backupDeviceSetting(selectdUnit);

    saveDeviceInfo(selectdUnit);

    //異常監視ランプに反映
    applyMonitorLamp(selectdUnit);
}

void MainWindow::determineDeviceAllSetting()
{
    ovrwrtDevicePreventFlag = false;

    //粘度監視上限/下限をグラフ設定に反映
    graphSettingUnitList[UNIT_ALL][GRAPH_SPECIFIED_UPPER]->setText(monitorSettingLEUnitList[UNIT_ALL][VISCOSITY_UPPER_LE]->text());
    graphSettingUnitList[UNIT_ALL][GRAPH_SPECIFIED_LOWER]->setText(monitorSettingLEUnitList[UNIT_ALL][VISCOSITY_LOWER_LE]->text());
    updateGraphMonitorringLineAllSetting();
    updateSettingAllToUnit();
    sendDeviceSettingAllCmd();
    backupDeviceSetting(UNIT_ALL);
    saveDeviceInfo(UNIT_ALL);

}

void MainWindow::showConfirmDialog(const QString &message, std::function<void()> yesActionFunc, bool noActionFlag)
{
    // 1. ダイアログの作成（ポインタで生成し、閉じたら削除するように設定）
    QDialog *dialog = new QDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowModality(Qt::WindowModal);
    dialog->setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);

    dialog->setStyleSheet(
        "QDialog {"
        "background-color: rgb(245, 245, 245); "
        "border: 2px solid #404040; "
        "border-radius:10px"
        "}"
        "QLabel { font-size: 30px; color: #333; }"
        "QPushButton { "
        "font-size: 30px; padding: 10px; background-color: white; color: #404040;"
        "border: 4px outset rgb(140, 140, 140);"
        "border-radius: 5px; }"
        );

    QVBoxLayout *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(30, 30, 30, 30); // 周囲に余裕を持たせる
    layout->setSpacing(20);

    QLabel *label = new QLabel(message, dialog);
    layout->addWidget(label, 0, Qt::AlignCenter);


    if(message == TEXT_DIALOG_NO1ENA) {
        // ダイアログ自体のサイズを大きく設定
        dialog->setFixedSize(700, 300);
    }
    else {
        QPushButton *okButton = new QPushButton("はい", dialog);
        layout->addWidget(okButton);

        // 2. ラムダ式で照合ロジックを記述
        connect(okButton, &QPushButton::clicked, dialog, [=]() {
            yesActionFunc();
            dialog->accept();
        });
        // ダイアログ自体のサイズを大きく設定
        dialog->setFixedSize(600, 300);
    }

    // --- 2. 表示位置を「画面上部」に設定（テンキー被り対策） ---
    // 画面中央ではなく、上から少し下げた位置に配置します
    QScreen *screen = QGuiApplication::primaryScreen();

    QRect screenGeometry = screen->geometry();
    int x = (screenGeometry.width() - dialog->width()) / 2;
    int y = (screenGeometry.height() - dialog->width()) / 2;
    dialog->move(x, y);

    const auto screens = QGuiApplication::screens();

    // セカンドディスプレイがあるか？
    if (screens.size() >= 2) {
        QScreen *secondScreen = screens.at(1);
        // セカンド画面の左上に移動
        QRect geom = secondScreen->geometry();
        dialog->move(geom.center());
    }

    if(noActionFlag == true) {
        QPushButton *noButton = new QPushButton("いいえ", dialog);
        layout->addWidget(noButton);

        connect(noButton, &QPushButton::clicked, dialog, [=]() {
            dialog->accept();
        });
    }

    // 3. 表示された後にフォーカスを当てる（少し遅らせるのがコツ）
    dialog->show();
}

void MainWindow::showDistrDialog(const QByteArray &distr)
{
    // 1. ダイアログの作成（ポインタで生成し、閉じたら削除するように設定）
    QDialog *dialog = new QDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowModality(Qt::WindowModal);
    dialog->setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);

    dialog->setStyleSheet(
        "QDialog {"
        "background-color: rgb(245, 245, 245); "
        "border: 2px solid #404040; "
        "border-radius:10px"
        "}"
        "QLabel { font-size: 30px; color: #333; }"
        "QPushButton { "
        "font-size: 30px; padding: 10px; background-color: white; color: #404040;"
        "border: 4px outset rgb(140, 140, 140);"
        "border-radius: 5px; }"
        );

    QVBoxLayout *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(30, 30, 30, 30); // 周囲に余裕を持たせる
    layout->setSpacing(20);

    QString distrText;
    for(int i = 0; i < distr.size(); ++i) {
        distrText.append(QString::number(distr[i]));
        distrText.append("U");
        if(i < distr.size() - 1) distrText.append(",");
    }

    QLabel *label = new QLabel(TEXT_DIALOG_DISTRI + distrText, dialog);
    label->setAlignment(Qt::AlignCenter);
    layout->addWidget(label, 0, Qt::AlignCenter);


    QPushButton *okButton = new QPushButton("はい", dialog);
    layout->addWidget(okButton);

    // ダイアログ自体のサイズを大きく設定
    dialog->setFixedSize(600, 300);

    // --- 2. 表示位置を「画面上部」に設定（テンキー被り対策） ---
    // 画面中央ではなく、上から少し下げた位置に配置します
    QScreen *screen = QGuiApplication::primaryScreen();

    QRect screenGeometry = screen->geometry();
    int x = (screenGeometry.width() - dialog->width()) / 2;
    int y = (screenGeometry.height() - dialog->width()) / 2;
    dialog->move(x, y);

    const auto screens = QGuiApplication::screens();

    // セカンドディスプレイがあるか？
    if (screens.size() >= 2) {
        QScreen *secondScreen = screens.at(1);
        // セカンド画面の左上に移動
        QRect geom = secondScreen->geometry();
        dialog->move(geom.center());
    }

    // 2. ラムダ式で照合ロジックを記述
    connect(okButton, &QPushButton::clicked, dialog, [=]() {
        dialog->accept();
    });

    // 3. 表示された後にフォーカスを当てる（少し遅らせるのがコツ）
    dialog->show();

}

void MainWindow::deleteSettingFile()
{
    // 1. 現在選択されているインデックスを取得
    QModelIndex proxyIndex = ui->tableView_SettingSave->currentIndex();
    if (!proxyIndex.isValid()) {
        // QMessageBox::warning(this, "警告", "削除する製品を選択してください。");
        return;
    }

    // 2. フィルタリングを使っている場合は、元のモデルのインデックスに変換
    QModelIndex sourceIndex = proxyModel->mapToSource(proxyIndex);

    // 3. 隠しデータ（ファイルパス）を取り出す
    // 製品名の列（0列目）のアイテムから取得
    QModelIndex nameIndex = model->index(sourceIndex.row(), 0);
    QString filePath = model->data(nameIndex, Qt::UserRole).toString();

    // 5. 物理ファイルを削除
    if (QFile::remove(filePath)) {
        // 6. 成功したらモデルから行を削除（画面からも消える）
        model->removeRow(sourceIndex.row());
    } else {
        QMessageBox::critical(this, "エラー", "ファイルの削除に失敗しました。");
    }
}

void MainWindow::readSelectedFile()
{
    if (m_selectedSettingFilePath.isEmpty()) return;

    QFile file(m_selectedSettingFilePath);
    if (!file.exists()) {
        QMessageBox::warning(this, "エラー",
                             QString("設定ファイルが見つかりません:\n%1").arg(m_selectedSettingFilePath));
        return;
    }
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "エラー",
                             QString("ファイルを開けません:\n%1").arg(m_selectedSettingFilePath));
        return;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        QMessageBox::warning(this, "JSONエラー", parseError.errorString());
        return;
    }

    // UIに反映
    applySettingToUI(doc.object());
}

void MainWindow::onRFDataReceived(const QByteArray &data)
{
    qDebug() <<"RFDataReceived: " << data.toHex() << "datasize" << data.size();
    qDebug() <<"RFDataReceived: sendReadTargetUnit" << sendReadTargetUnit;

    // ui->debugRcvData->setText(data.toHex());
    //データの先頭がSTXの場合は通信の先頭から受信
    if(data[0] == CMD_STX) {
        //通信先粘度コントローラ番号を取得
        int fvcNo = viscoctrl->getTargetFvcNo(data.mid(1));
        qDebug() << "FVC No" << fvcNo;
        int rslt = viscoctrl->getResResult(data.mid(3));
        qDebug() << "Res Rslt" << rslt;
        if(rslt == RSLT_OK) {
            CmdType type = cmdQueue.head();
            qDebug() << "Cmd type" << type;
            if(type == AllRead) {
                //既に受信中に別の読み出しを受信した場合は破棄（タイムアウト後の受信を想定）
                if(receiveReadParaFlag == true) {
                    qDebug() << "!!!!!!!!!receiveReadParaFlag == true";
                    return;
                }
                //読み出しタイマ停止中に読み出しを受信した場合は破棄（タイムアウト後の受信を想定）
                if(!waitReadParaResTimer->isActive()) {
                    qDebug() << "!!!!!!!!!waitReadParaResTimer->isActive()";
                    return;
                }
                receiveReadParaFlag = true;
                //パラメータ読み出しの場合はXBeeの通信制約により複数回に分割して送信されるため、バッファに溜める
                commState = WaitingResp;
                int dataSize = data.size() - FLAME_HEADER_SIZE;
                // qDebug() << "onRFDataReceived dataSize first" << dataSize;
                rcvBuffer.append(data.mid(5), dataSize);
                //親機No2側にG/Wする
                if(sendReadTargetUnit == 0) {
                    //先頭ユニットの場合は、親機No2の生存確認のため、送信する
                    sendAllparameterHeadToBaseNo2(data.mid(5), dataSize);
                }
                else {
                    //先頭ユニット以降はLOST中は送信しない
                     if(baseNo2LostFlag == false)  sendAllparameterHeadToBaseNo2(data.mid(5), dataSize);
                }
            }
            else if(type == AllWrite) {
                //書き込み待ちタイマ停止中に結果を受信した場合は破棄（タイムアウト後の受信を想定）
                if(!waitWriteResTimer->isActive()) {
                    qDebug() << "AllWrite !!!!!!!!!waitWriteResTimer->isActive()";
                    return;
                }
                waitWriteResTimer->stop();
                clearWaitState();
                //一括書き込みの場合は次のユニットに対して書き込みを行う
                if(sendWriteTargetUnit < sendAllUnitAdrress.size() - 1) nextAllWrite();
                else {
                    setEnableAllWriteBtn(true);
                    nextSendSerialData();
                }
            }
            else if(type == WriteGW) {
                waitWriteResTimer->stop();
                //親機No2に書き込み結果をGWする
                clearWaitState();
                QByteArray tmp = data;
                tmp[0] = CMD_STX_RSP_GW;
                int frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, baseAdrress[BASE_NO2],
                                                         reinterpret_cast<const unsigned char*>(tmp.constData()),
                                                         tmp.size());
                QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
                qDebug() << "sendResp_GW" << sendByteArray.toHex();
                trySendSerialData(ResponseGW, sendByteArray);
            }
            else {
                //UnitWrite
                waitWriteResTimer->stop();
                //読み出した設定ファイルの書き込みの場合は、書き込み完了数を確認
                checkFileApplyCount();
                clearWaitState();
                nextSendSerialData();
            }
        }
        else {
            //OK以外のフェールは未検討
        }
    }
    else if(data[0] == CMD_STX_OPE_GW) {
        qDebug() << "data[0] == CMD_STX_OPE_GW";
        int fvcNo = viscoctrl->getTargetFvcNo(data.mid(1)) - 1;
        qDebug() << "FVC No data" << fvcNo << data.toHex();
        if(baseUnitNo == BASE_NO1) {
            //親機No2からのコマンドは送信先を子機に変換して送信する（Unit1 = 0とするため、変換結果から-1する）
            QByteArray tmp = data;
            tmp[0] = CMD_STX;
            tmp.replace(1, 2, "01");    //子機に対してはFVCは01固定
            int frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, unitAdrress[fvcNo],
                                                     reinterpret_cast<const unsigned char*>(tmp.constData()),
                                                     tmp.size());
            QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
            qDebug() << "sendWrite_GW BASE_NO1" << sendByteArray.toHex();
            trySendSerialData(WriteGW, sendByteArray);
        }
        else {
            //親機No1が読み出したパラメータの先頭を受信
            receiveReadParaUnitNo = fvcNo;
            //親機No1を経由した子機からのコマンド
            qDebug() << "onRFDataReceived CMD_STX_OPE_GW from BASE_NO1 fvcNo:" << fvcNo;
            int dataSize = data.size() - FLAME_HEADER_SIZE;
            // qDebug() << "onRFDataReceived dataSize first" << dataSize;
            rcvBuffer.append(data.mid(5), dataSize);
        }
    }
    else if(data[0] == CMD_STX_RSP_GW) {
        //書き込み待ちタイマ停止中に結果を受信した場合は破棄（タイムアウト後の受信を想定）
        if(!waitWriteResTimer->isActive()) {
            qDebug() << "CMD_STX_RSP_GW!!!!!!!!!waitWriteResTimer->isActive()";
            return;
        }
        qDebug() << "CMD_STX_RSP_GW etWriteGW:" << etWriteGW.elapsed();
        waitWriteResTimer->stop();
        int rslt = viscoctrl->getResResult(data.mid(3));
        CmdType type = cmdQueue.head();
      // qDebug() << "onRFDataReceived CMD_STX_RSP_GW rslt:" << rslt << "next" << type << sendWriteTargetUnit << sendAllUnitAdrress.size();
        if(type != WriteGW) {
            if(sendWriteTargetUnit < sendAllUnitAdrress.size() - 1) nextAllWrite();
            else {
                setEnableAllWriteBtn(true);
                clearWaitState();
                nextSendSerialData();
            }
        }
        else {
            //読み出した設定ファイルの書き込みの場合は、書き込み完了数を確認
            checkFileApplyCount();
            clearWaitState();
            nextSendSerialData();
        }
        if(rslt == RSLT_OK) {
            //何もしない
        }
    }
    else if(static_cast<uchar>(data[0]) == CMD_DISTRI_STX) {
        //振分設定操作
        qDebug() << "onRFDataReceived CMD_DISTRI_STX" << data;
        //ボタン情報から渡す
        updateDistriUnitSts(data.mid(2));
        on_DistriButtonClicked();
        updateSendUnitAdrress();
        //パラメータ読み出し中に変更した場合は、最初のユニットから読み出し直す
        if(baseUnitNo == BASE_NO1) changeDistriFlag = true;
    }
    else if(static_cast<uchar>(data[0]) == CMD_PING_STX) {
        //生存確認
        if(baseUnitNo == BASE_NO2) {
            qDebug() << "生存確認 from No1";
            //親機No1に即返信する
            QByteArray pingData = sendPing();
            QMetaObject::invokeMethod(serialworker, "sendData",
                                  Qt::QueuedConnection,
                                  Q_ARG(QByteArray, pingData));

            // trySendSerialData(PingRes, pingData);
        }
        else {
            //Ping待ちタイマ停止中に読み出しを受信した場合は破棄（タイムアウト後の受信を想定）
            if(!waitPingResTimer->isActive()) {
                qDebug() << "!!!!!!!!!waitPingResTimer->isActive()";
                qDebug() << "Ping time:" << etPing.elapsed();
                return;
            }
            qDebug() << "生存確認 from No2"<< baseNo2LostFlag << baseNo2InitBootFlag;
            //親機No2から返信があった場合は次のコマンドを送信する
            qDebug() << "PingOK OK OK" << etPing.elapsed();
            if(baseNo2LostFlag == true) {
                //親機No2が起動した場合は、振分設定を揃えるために送信する
                baseNo2LostFlag = false;
                sendDistriSetting(unitSts);
            }
            else if(baseNo2InitBootFlag == true) {
                //親機No2が起動した場合は、振分設定を揃えるために送信する
                baseNo2InitBootFlag = false;
                sendDistriSetting(unitSts);
            }
            waitPingResTimer->stop();
            clearWaitState();
            nextSendSerialData();
        }
    }
    else if(static_cast<uchar>(data[0]) == CMD_UNIT_ENBL_STX) {
        changeUnitEnable(data[1], data[2]);
    }
    //データの先頭がSTXでない場合は、前回の通信の途中から受信
    else {
        if(baseUnitNo == BASE_NO1) {
            CmdType type = cmdQueue.head();
            qDebug() << "onRFDataReceived dataSize continue" << type;
            if(type == AllRead) {
                int index = data.indexOf(char(CMD_ETX));
                // qDebug() << "onRFDataReceived index" << index;
                if(index != -1) {
                    waitReadParaResTimer->stop();
                    receiveReadParaFlag = false;
                    //CMD_ETXが見つかれば全パラメータ受信したと判定
                    clearWaitState();
                    rcvBuffer.append(data.left(index));
                    qDebug() << "onRFDataReceived dataSize end" << rcvBuffer.size();
                    //パラメータ読み出し中に変更した場合は、最初のユニットから読み出し直す
                    if(changeDistriFlag == true) {
                        qDebug() << "振分設定変更後の読み出し受信" << sendReadTargetUnit;
                        changeDistriFlag = false;
                        //キュー済みのAllReadコマンドは削除する
                        dequeueAllReadCmd();
                        startReadAllParameter();
                    }
                    else {
                        qDebug() << "受信した読み出し順番" << sendReadTargetUnit;
                        receiveAllParameter(useUnitAdrress[sendReadTargetUnit].unitNo, rcvBuffer);
                        //親機No2側にG/Wする
                        if((baseNo2LostFlag == false) ||
                           ((baseNo2LostFlag == true) && (sendReadTargetUnit == 0))) sendAllparameterMidEndToBaseNo2(data, data.size());
                        //次の子機のパラメータを読み出す
                        nextReadAllParameter();
                    }
                    rcvBuffer.clear();
                }
                else {
                    //CMD_ETXが見つからなければパラメータ途中と判定
                    commState = WaitingResp;
                    int dataSize = data.size();
                    rcvBuffer.append(data, dataSize);
                    qDebug() << "onRFDataReceived dataSize continue" << rcvBuffer.size() << rcvBuffer;
                    //親機No2側にG/Wする
                    if((baseNo2LostFlag == false) ||
                            ((baseNo2LostFlag == true) && (sendReadTargetUnit == 0))) sendAllparameterMidEndToBaseNo2(data, data.size());
                }
            }
        }
        else {
            //親機No1が読み出したパラメータの分割分を受信
            int index = data.indexOf(char(CMD_ETX));
            // qDebug() << "onRFDataReceived index" << index;
            if(index != -1) {
                qDebug() << "onRFDataReceived BASE_NO2 END" << rcvBuffer.size();
                //CMD_ETXが見つかれば全パラメータ受信したと判定
                rcvBuffer.append(data.left(index));
                if(errNo1 == true) {
                    dialogReject();
                    errNo1 = false;
                }
                waitNo1EnaTimer->start(TIME_WAIT_NO1ENA);
                receiveAllParameter(receiveReadParaUnitNo, rcvBuffer);
                rcvBuffer.clear();
            }
            else {
                qDebug() << "onRFDataReceived BASE_NO2 MID";
                //CMD_ETXが見つからなければパラメータ途中と判定
                int dataSize = data.size();
                rcvBuffer.append(data, dataSize);
            }
        }
    }
}

void MainWindow::onSerialErrorOccurred(const QString &error)
{
    qDebug() <<"Serial Error: " << error;
}

void MainWindow::onMonitorSettingChanged(int unit, int type, bool checked)
{
    if(unit == UNIT_ALL) {
    }
    else {
        ovrwrtDevicePreventFlag = true;
    }
}

void MainWindow::onRefillMonitorSolventOn(int unit)
{
    showConfirmDialog(TEXT_DIALOG_RFLSLV, [this, unit] () {
        this->sendRefillMonitorSolventOn(unit);
        RefillSolventButtonList[unit]->setStyleSheet(stylesheet_BtnNormal);
    },
                      true);
}

void MainWindow::onRefillMonitorInkOn(int unit)
{
    showConfirmDialog(TEXT_DIALOG_RFLINK, [this, unit] () {
        this->sendRefillMonitorInkOn(unit);
        RefillInkButtonList[unit]->setStyleSheet(stylesheet_BtnNormal);
    },
                      true);
}

void MainWindow::onResetExe(int unit)
{
    QString txt;
    txt.append(TEXT_DIALOG_RESET_1);
    txt.append(QString::number(unit + 1));
    txt.append("\n");
    txt.append(TEXT_DIALOG_RESET_2);
    showConfirmDialog(txt, [this, unit] () {
        this->sendResetExe(unit);
    },
                      true);
}

void MainWindow::onSettingUnitLineEditEditingFinished()
{
    auto *le = qobject_cast<QLineEdit*>(sender());
    if (!le) return;

    const bool showSign = le->property("showSign").toBool();
    double value;
    bool ok = false;
    if(showSign == true) {
        QString tmp = le->text().remove(QChar(0x00B1));
        value = tmp.toDouble(&ok);
    }
    else {
        value = le->text().toDouble(&ok);
    }

    if (!ok) {
        le->setText(le->property("lastValue").toString());
        return;
    }

    // ---A と B の相関バリデーション ---
    QString currentKey = le->property("paramKey").toString();
    QString suffix = le->property("unitSuffix").toString();

#if 0
    // 比較対象のペアを定義
    if (currentKey == "ViscosityUpperLE" || currentKey == "ViscosityLowerLE") {
        QString targetKey = (currentKey == "ViscosityUpperLE") ? "ViscosityLowerLE" : "ViscosityUpperLE";
        // 同じ suffix ("1"なら"1"、"All"なら"All") の相方を探す
        QString targetName = QString("%1_Unit_%2").arg(targetKey).arg(suffix);
        QLineEdit *peer = findChild<QLineEdit*>(targetName);

        if (peer) {
            bool pOk = false;
            double pVal = (peer->property("showSign").toBool())
                              ? peer->text().remove(QChar(0x00B1)).toDouble(&pOk)
                              : peer->text().toDouble(&pOk);
            if (pOk) {
                // 条件: ViscosityUpperLE > ViscosityLowerLE
                double valA = (currentKey == "ViscosityUpperLE") ? value : pVal;
                double valB = (currentKey == "ViscosityUpperLE") ? pVal : value;

                if (valA <= valB) {
                    qDebug() << "Validation Failed: ParamA must be > ParamB" << valA << valB;
                    le->setText(le->property("lastValue").toString());
                    return; // 条件を満たさないので終了
                }
            }
        }
    }
#endif

    const double min = le->property("min").toDouble();
    const double max = le->property("max").toDouble();
    //型に関係なく clamp
    // qDebug() << "onSettingUnitLineEditEditingFinished" << le->objectName()  << min << max << value;
    value = std::clamp(value, min, max);

    const QString type = le->property("type").toString();
    QString text;
    //表示時に型を反映
    if (type == "int") {
        int iv = static_cast<int>(std::llround(value));
        le->setText(QString::number(iv));
    } else {
        le->setText(QString::number(value, 'f', 1));
    }
    if (showSign) {
        text.append(QChar(0x00B1)); // ±
        text.append(le->text());
        le->setText(text);
    }

    le->setProperty("lastValue", le->text());
}

void MainWindow::onParameterChanged(int unitIdx, int paramIdx)
{
    qDebug() << "onParameterChanged" << unitIdx << paramIdx << allPara[unitIdx][paramIdx];
    CmdType type;
    unsigned long long sendAddress;
    QByteArray tmp;
    if(baseUnitNo == BASE_NO1) {
        sendAddress = unitAdrress[selectdUnit];
        tmp = viscoctrl->getCmdChangePara(BASE_NO1, paramIdx,  unitParameterList[unitIdx][paramIdx]->text().toInt());
        type = UnitWrite;
    }
    else {
        //親機No1に送信する
        sendAddress = baseAdrress[BASE_NO1];
        //親機No2からNo1を経由して子機に設定する場合はFVCに子機Noを設定
        tmp = viscoctrl->getCmdChangePara(unitIdx + 1, paramIdx, unitParameterList[unitIdx][paramIdx]->text().toInt());
        type = WriteGW;
    }

    int frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, sendAddress,
                                             reinterpret_cast<const unsigned char*>(tmp.constData()),
                                             tmp.size());
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
    qDebug() << "onParameterChanged" << sendByteArray.toHex();
#ifndef DEBUG_ON
    trySendSerialData(type, sendByteArray);
#endif

}

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    //印刷色設定
    if (event->type() == QEvent::MouseButtonPress) {
        QLabel* clickedLabel = qobject_cast<QLabel*>(obj);
        if (clickedLabel && printColorLabelList.contains(clickedLabel)) {
            changeLabelColor(clickedLabel);
            return true;
        }
    }
    //全体監視SP変更
    if (event->type() == QEvent::MouseButtonPress) {
        QLabel* clickedLabel = qobject_cast<QLabel*>(obj);
        if (clickedLabel && overallMonitorSpLabelList.contains(clickedLabel)) {
            changeSpValue(clickedLabel);
            return true;
        }
    }
    //ラインエディット選択時の既存テキスト全選択
    else if (event->type() == QEvent::FocusIn) {
        if (auto le = qobject_cast<QLineEdit*>(obj)) {
            QTimer::singleShot(0, le, &QLineEdit::selectAll);
        }
    }
    else if (event->type() == QEvent::KeyPress) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);

        // エンターキー（通常およびテンキー）が押されたかチェック
        if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {

            // 送信元が LineEdit かどうかを確認
            QLineEdit *lineEdit = qobject_cast<QLineEdit*>(obj);
            if (lineEdit) {
                // 1. キーボードを隠す
                qApp->inputMethod()->hide();
                // 2. フォーカスを外す（これが重要：これでキーボードが消えるきっかけを作る）
                lineEdit->clearFocus();

                return true; // イベントをここで消費
            }
        }
    }
    else {

    }

    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::changeLabelColor(QLabel* label)
{
    SelectColorDialog dlg(this);
    QColor text;
    if (dlg.exec() == QDialog::Accepted) {
        applyColorToLabel(label, dlg.selectedStyle());
    }
    //色を未選択の場合はユニットボタンに反映させない
    if(dlg.selectedStyle() != "") reflectColorToUnitNoButton(label, dlg.selectedStyle());
}

void MainWindow::changeSpValue(QLabel *label)
{
    int index = overallMonitorSpLabelList.indexOf(label);
    if(index >= 0 && index < overallMonitorSpLabelList.size()) {
        selectdUnit = index;
        showSettingSpValue(false);
    }
}

void MainWindow::readAllParameterTimeout()
{
    qDebug() << "readAllParameterTimeout";
    startReadAllParameter();
}

void MainWindow::waitReadParaResTimeout()
{
    waitReadParaResTimer->stop();
    qDebug() << "waitReadParaResTimeout!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!";
    // resendReadAllParameter();
    //通信異常とみなし、再送せずに次のユニットに送信する
    clearWaitState();
    // clearUnitParaInfo(sendReadTargetUnit);
    int unitNo = useUnitAdrress[sendReadTargetUnit].unitNo;
    commMntrLampList[unitNo]->setStyleSheet(stylesheet_LedNg);
    monitorLampUnitList[unitNo][ERR_LAMP]->setStyleSheet(stylesheet_LedNg);
    errLampLabelList[unitNo]->setStyleSheet(stylesheet_LedNg);
    unitGroupBox[unitNo][0]->setEnabled(false);
    unitGroupBox[unitNo][0]->setStyleSheet(
        "background-color: rgba(120, 120, 120, 100);"
        "border-color: rgba(255, 255, 255,0);"
        );
    if(ui->stackedWidget->currentIndex() == (int)Page::IDX_UNITSET) {
        if(selectdUnit == unitNo) {
            ui->stackedWidget->widget((int)Page::IDX_UNITSET)->setStyleSheet(
                        "background-color: rgb(120, 120, 120);"
                        "border: 2px solid rgb(80, 80, 80);"
                        );
            ui->stackedWidget->widget((int)Page::IDX_UNITSET)->setEnabled(false);
        }
    }
    //表示灯：赤点灯
    errUnit[unitNo] = true;
    //異常有無を表示灯に反映する
    applyIndicatorLight();
    //親機No2にユニットから応答がないことを通知する
    sendUnitEnable(unitNo, false);
    nextReadAllParameter();
    //タイムアウトにより通常時よりも次回のパラメータ読み出し周期タイマの開始時間を圧迫したため、その分延長する
    int time = TIME_WAIT_READRES - TIME_AVG_READRES;
    extendTimer(readAllParaTimer, time);
}

void MainWindow::waitWriteResTimeout()
{
    qDebug() << "waitWriteResTimeout";
    waitWriteResTimer->stop();
    if(cmdQueue.head() == AllWrite) {
        clearWaitState();
        //一括書き込みの場合は次のユニットに対して書き込みを行う
        if(sendWriteTargetUnit < sendAllUnitAdrress.size() - 1) nextAllWrite();
        else {
            setEnableAllWriteBtn(true);
            nextSendSerialData();
        }
    }
    else {
        //読み出した設定ファイルの書き込みの場合は、書き込み完了数を確認
        checkFileApplyCount();
        clearWaitState();
        nextSendSerialData();
    }
    //タイムアウトにより通常時よりも次回のパラメータ読み出し周期タイマの開始時間を圧迫したため、その分延長する
    int time = TIME_WAIT_READRES - TIME_AVG_WRITERES;
    extendTimer(readAllParaTimer, time);

}

void MainWindow::waitPingResTimeout()
{
    qDebug() << "waitPingResTimeout";
    baseNo2LostFlag = true;
    baseNo2InitBootFlag = false;
    waitPingResTimer->stop();
    clearWaitState();
    //Ping受信時の送信予定だったコマンドをキューから削除
    clearWaitState();
    nextSendSerialData();
}

void MainWindow::waitNo1EnaTimeout()
{
    waitNo1EnaTimer->stop();
    errNo1 = true;
    applyIndicatorLight();
    showConfirmDialog(TEXT_DIALOG_NO1ENA, [this]() {
    },
                      false);

}

void MainWindow::testTimeout()
{
    // //Graph Test
    // sendReadTargetUnit = 0;
    // // qDebug() << "testTimeout" << testCount << sendReadTargetUnit;
    // if(sendReadTargetUnit == 0) {
    //     setGraphData(14.5 + (testCount / 10));
    //     pvValueLabelList[sendReadTargetUnit]->setText(QString::number((145 + testCount) / 10, 'f', 1));
    //     ui->PvValueLabel_Selected_Unit->setText(QString::number((145 + testCount) / 10, 'f', 1));
    //     if(testUp == 0) testCount++;
    //     else testCount--;
    //     if(testCount >= 10) testUp = 1;
    //     else if(testCount <= 0) testUp = 0;
    // }
    // else {
    //     setGraphData(17 + testCount / 10);
    // }
}

void MainWindow::setNewSpValueSlot(QByteArray val)
{
    int frmSize;
    QString displaySpVal = QString::fromLatin1(val).insert(2, '.');
    QByteArray tmp;
    unsigned long long sendAddress;
    CmdType type;

    for(int i = 0; i < sendAllUnitAdrress.size(); ++i) qDebug() << "sendAllUnitAdrress unitNo" << i << sendAllUnitAdrress[i].adrress;
    if(sendAllUnitAdrress.isEmpty()) return;

    if(baseUnitNo == BASE_NO1) {
        //親機No1から子機に設定する場合はFVCは01固定
        tmp = viscoctrl->getCmdSetSpValue(0, val);
        if(ui->stackedWidget->currentIndex() == (int)Page::IDX_ALLSET) {
            //1台目から順次設定する
            qDebug() << "setNewSpValueSlot All" << val << displaySpVal;
            sendWriteTargetUnit = 0;
            sendAddress = sendAllUnitAdrress[sendWriteTargetUnit].adrress;
            type = AllWrite;
            ui->SpValueLabel_Selected_All->setText(displaySpVal);
            //振分対象ユニットに反映
            updateSpAllToUnit();
            updateGraphSpLineAllSetting();
            //一括書き込み中は、次の一括書き込みを抑制するためにボタンを無効にする
            setEnableAllWriteBtn(false);
        }
        else {
            qDebug() << "setNewSpValueSlot Selected" << val << displaySpVal;
            sendAddress = unitAdrress[selectdUnit];
            type = UnitWrite;
            ui->SpValueLabel_Selected_Unit->setText(displaySpVal);
            spValueLabelList[selectdUnit]->setText(displaySpVal);
            updateGraphSpLineUnitSetting();
        }
    }
    else {
        //一括送信用に保持しておく
        allSpVal = val;
        //親機No1に送信する
        sendAddress = baseAdrress[BASE_NO1];
        //親機No2からNo1を経由して子機に設定する場合はFVCに子機Noを設定
        //UnitNo1に送信する場合はFVCを01とするためUnitNoに+1する
        if(ui->stackedWidget->currentIndex() == (int)Page::IDX_ALLSET) {
            sendWriteTargetUnit = 0;
            tmp = viscoctrl->getCmdSetSpValue(sendAllUnitAdrress[sendWriteTargetUnit].unitNo + 1, val);
            type = AllSpWrite;
            ui->SpValueLabel_Selected_All->setText(displaySpVal);
            updateGraphSpLineAllSetting();
            //一括書き込み中は、次の一括書き込みを抑制するためにボタンを無効にする
            setEnableAllWriteBtn(false);
        }
        else {
            tmp = viscoctrl->getCmdSetSpValue(selectdUnit + 1, val);
            type = WriteGW;
            ui->SpValueLabel_Selected_Unit->setText(displaySpVal);
            spValueLabelList[selectdUnit]->setText(displaySpVal);
            updateGraphSpLineUnitSetting();
        }
    }
    qDebug() << "sendWriteSpValue" << tmp.toHex();
    memset(&writeAllCmd, 0, sizeof(writeAllCmd));
    memcpy(&writeAllCmd, tmp.constData(), qMin(static_cast<int>(sizeof(writeAllCmd)), tmp.size()));
    writeAllCmdSize = tmp.size();
    frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, sendAddress,
                                         reinterpret_cast<const unsigned char*>(tmp.constData()),
                                         tmp.size());
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
    qDebug() << "sendWriteSpValue" << sendByteArray.toHex();
#ifndef DEBUG_ON
    trySendSerialData(type, sendByteArray);
#endif
}

void MainWindow::on_OverallMonitoringBtn_clicked()
{
    if(ui->stackedWidget->currentIndex() == (int)Page::IDX_ALLSET) {
        cancelGraphSetting(UNIT_ALL);
        cancelDeviceSetting(UNIT_ALL);
    }
    else if(ui->stackedWidget->currentIndex() == (int)Page::IDX_UNITSET) {
        cancelGraphSetting(selectdUnit);
        cancelDeviceSetting(selectdUnit);
    }
    else if(ui->stackedWidget->currentIndex() == (int)Page::IDX_DISTRI) {
        qDebug() << "on_OverallMonitoringBtn_clicked bk_unitSts" << bk_unitSts;
        unitSts = bk_unitSts;
        updateDistriUnitSts(bk_unitSts);
        on_DistriButtonClicked();
        saveDistrInfo();
    }
    else {}
    setScreenPage(Page::IDX_ALLMONITOR);
}

void MainWindow::on_AllUnitSettingBtn_clicked()
{
    if(ui->stackedWidget->currentIndex() == (int)Page::IDX_UNITSET) {
        cancelGraphSetting(selectdUnit);
        cancelDeviceSetting(selectdUnit);
    }
    else if(ui->stackedWidget->currentIndex() == (int)Page::IDX_DISTRI) {
        qDebug() << "on_AllUnitSettingBtn_clicked bk_unitSts" << bk_unitSts;
        unitSts = bk_unitSts;
        updateDistriUnitSts(bk_unitSts);
        on_DistriButtonClicked();
        saveDistrInfo();
    }
    backupGraphSetting(UNIT_ALL);
    backupDeviceSetting(UNIT_ALL);
    setScreenPage(Page::IDX_ALLSET);
}


void MainWindow::on_DistributionSettingBtn_clicked()
{
    qDebug() << "on_DistributionSettingBtn_clicked unitSts" << unitSts;

    bk_unitSts = unitSts;
    if(ui->stackedWidget->currentIndex() == (int)Page::IDX_ALLSET) {
        cancelGraphSetting(UNIT_ALL);
        cancelDeviceSetting(UNIT_ALL);
    }
    else if(ui->stackedWidget->currentIndex() == (int)Page::IDX_UNITSET) {
        cancelGraphSetting(selectdUnit);
        cancelDeviceSetting(selectdUnit);
    }
    else {}
    setScreenPage(Page::IDX_DISTRI);
}


void MainWindow::on_ErrorDetailsBtn_clicked()
{
    if(ui->stackedWidget->currentIndex() == (int)Page::IDX_ALLSET) {
        cancelGraphSetting(UNIT_ALL);
        cancelDeviceSetting(UNIT_ALL);
    }
    else if(ui->stackedWidget->currentIndex() == (int)Page::IDX_UNITSET) {
        cancelGraphSetting(selectdUnit);
        cancelDeviceSetting(selectdUnit);
    }
    else if(ui->stackedWidget->currentIndex() == (int)Page::IDX_DISTRI) {
        unitSts = bk_unitSts;
        updateDistriUnitSts(bk_unitSts);
        on_DistriButtonClicked();
        saveDistrInfo();
    }
    else {}
    setScreenPage(Page::IDX_ERR);
}


void MainWindow::on_SettingBtn_clicked()
{
    if(ui->stackedWidget->currentIndex() == (int)Page::IDX_ALLSET) {
        cancelGraphSetting(UNIT_ALL);
        cancelDeviceSetting(UNIT_ALL);
    }
    else if(ui->stackedWidget->currentIndex() == (int)Page::IDX_UNITSET) {
        cancelGraphSetting(selectdUnit);
        cancelDeviceSetting(selectdUnit);
    }
    else if(ui->stackedWidget->currentIndex() == (int)Page::IDX_DISTRI) {
        unitSts = bk_unitSts;
        updateDistriUnitSts(bk_unitSts);
        on_DistriButtonClicked();
        saveDistrInfo();
    }
    else {}
    setScreenPage(Page::IDX_SETTING);
}


void MainWindow::on_SystemBtn_clicked()
{
    if(ui->stackedWidget->currentIndex() == (int)Page::IDX_ALLSET) {
        cancelGraphSetting(UNIT_ALL);
        cancelDeviceSetting(UNIT_ALL);
    }
    else if(ui->stackedWidget->currentIndex() == (int)Page::IDX_UNITSET) {
        cancelGraphSetting(selectdUnit);
        cancelDeviceSetting(selectdUnit);
    }
    else if(ui->stackedWidget->currentIndex() == (int)Page::IDX_DISTRI) {
        unitSts = bk_unitSts;
        updateDistriUnitSts(bk_unitSts);
        on_DistriButtonClicked();
        saveDistrInfo();
    }
    else {}
    setSystemSubPage(SystemSubPage::PAGE_TOP);
    setScreenPage(Page::IDX_SYSTEM);
}


void MainWindow::on_UnitNoBtn_Unit1_clicked()
{
    setUnitSettingScreen(UnitNo::UNIT_NO1);
}


void MainWindow::on_UnitNoBtn_Unit2_clicked()
{
    setUnitSettingScreen(UnitNo::UNIT_NO2);
}


void MainWindow::on_UnitNoBtn_Unit3_clicked()
{
    setUnitSettingScreen(UnitNo::UNIT_NO3);
}


void MainWindow::on_UnitNoBtn_Unit4_clicked()
{
    setUnitSettingScreen(UnitNo::UNIT_NO4);
}


void MainWindow::on_UnitNoBtn_Unit5_clicked()
{
    setUnitSettingScreen(UnitNo::UNIT_NO5);
}


void MainWindow::on_UnitNoBtn_Unit6_clicked()
{
    setUnitSettingScreen(UnitNo::UNIT_NO6);
}


void MainWindow::on_UnitNoBtn_Unit7_clicked()
{
    setUnitSettingScreen(UnitNo::UNIT_NO7);
}


void MainWindow::on_UnitNoBtn_Unit8_clicked()
{
    setUnitSettingScreen(UnitNo::UNIT_NO8);
}


// void MainWindow::on_UnitNoBtn_Unit9_clicked()
// {
//     setUnitSettingScreen(UnitNo::UNIT_NO9);
// }


// void MainWindow::on_UnitNoBtn_Unit10_clicked()
// {
//     setUnitSettingScreen(UnitNo::UNIT_NO10);
// }

#if 0
void MainWindow::on_RadioButtonClicked()
{
    QPushButton *clickedButton = qobject_cast<QPushButton*>(sender());
    if (!clickedButton) {
        return;
    }

    int clickedRow = -1;
    int clickedCol = -1;
    // クリックされたボタンの行と列を見つける
    for (int row = 0; row < maxUnitNum; ++row) {
        for (int col = 0; col < DISTRI_COUNT; ++col) {
            if (distriRadioButtons[row][col] == clickedButton) {
                clickedRow = row;
                clickedCol = col;
                break;
            }
        }
        if (clickedRow != -1) {
            break;
        }
    }

    // 縦方向の依存関係チェック (1行目、インデックス0)
    if (clickedRow == static_cast<int>(UnitNo::UNIT_NO1)) {
        if (!distriRadioButtons[static_cast<int>(UnitNo::UNIT_NO2)][clickedCol]->isChecked()) {
            for (int row = 2; row < maxUnitNum; ++row) {
                if (distriRadioButtons[row][clickedCol]->isChecked()) {
                    return;
                }
            }
        }
    }
    // 縦方向の依存関係チェック (最終行目、最終行ー1行目)
    else if ((clickedRow == maxUnitNum - 1 ) && (maxUnitNum > 1)) {
        if (!distriRadioButtons[maxUnitNum - 2][clickedCol]->isChecked()) {
            for (int row = 0; row < maxUnitNum - 2; ++row) {
                if (distriRadioButtons[row][clickedCol]->isChecked()) {
                    return;
                }
            }
        }
    }
    // 縦方向の依存関係チェック (2行目から9行目、インデックス1から8)
    else {
#if 1
        bool aboveIsOn = false;
        // 上の行のボタンがONかチェック
        if (distriRadioButtons[clickedRow - 1][clickedCol]->isChecked()) {
            aboveIsOn = true;
        }
        else if (distriRadioButtons[clickedRow - 1][DISTRI_NOUSE]->isChecked()) {
            aboveIsOn = true;
        }

        bool belowIsOn = false;
        // 下の行のボタンがONかチェック
        if (distriRadioButtons[clickedRow + 1][clickedCol]->isChecked()) {
            belowIsOn = true;
        }
        else if ((clickedCol == 1) && (distriRadioButtons[clickedRow + 1][DISTRI_NOUSE]->isChecked())) {
            belowIsOn = true;
        }

        // もし上下のボタンが両方ともOFFの場合、ONにしようとする操作を無効化する
        // clicked()シグナルは状態変更後に発生するため、clickedButton->isChecked()はtrueになっている
        if (!aboveIsOn && !belowIsOn) {
            clickedButton->setChecked(false); // ボタンをOFFの状態に戻す
            return; // これ以上の処理を行わない
        }
#else
        bool aboveIsOn = false;
        // 上の行のボタンがONかチェック
        if (distriRadioButtons[clickedRow - 1][clickedCol]->isChecked()) {
            aboveIsOn = true;
        }
        // else if (distriRadioButtons[clickedRow - 1][DISTRI_NOUSE]->isChecked()) {
        //     aboveIsOn = true;
        // }

        bool belowIsOn = false;
        // 下の行のボタンがONかチェック
        if (distriRadioButtons[clickedRow + 1][clickedCol]->isChecked()) {
            belowIsOn = true;
        }
        // else if ((clickedCol == 1) && (distriRadioButtons[clickedRow + 1][DISTRI_NOUSE]->isChecked())) {
        //     belowIsOn = true;
        // }

        // もし上下のボタンが両方ともOFFの場合、ONにしようとする操作を無効化する
        // clicked()シグナルは状態変更後に発生するため、clickedButton->isChecked()はtrueになっている
        if (!aboveIsOn && !belowIsOn) {
            clickedButton->setChecked(false); // ボタンをOFFの状態に戻す
            return; // これ以上の処理を行わない
        }

#endif
    }

    // 横方向の排他制御
    for (int col = 0; col < DISTRI_COUNT; ++col) {
        if (col == clickedCol) {
            // クリックされたボタンをONにする
            distriRadioButtons[clickedRow][col]->setChecked(true);
            distriRadioButtons[clickedRow][col]->setStyleSheet(stylesheet_radioButtonOn);
            // 振分ユニット番号の色を変更する
            if(col == baseUnitNo) {
                distriUnitNoList[clickedRow]->setStyleSheet(stylesheet_distriUnitNoLabelOn);
                unitGroupBox[clickedRow][0]->show();
                unitGroupBox[clickedRow][1]->show();
                settingUnitNoButtonList[clickedRow]->show();
            }
            else if(col ==  DISTRI_NOUSE) {
                distriUnitNoList[clickedRow]->setStyleSheet(stylesheet_distriUnitNoLabelNoUse);
                unitGroupBox[clickedRow][0]->hide();
                unitGroupBox[clickedRow][1]->hide();
                settingUnitNoButtonList[clickedRow]->hide();
            }
            else {
                distriUnitNoList[clickedRow]->setStyleSheet(stylesheet_distriUnitNoLabelOff);
                unitGroupBox[clickedRow][0]->show();
                unitGroupBox[clickedRow][1]->show();
                settingUnitNoButtonList[clickedRow]->show();
            }
        } else {
            // 同じ行の他のボタンをOFFにする
            distriRadioButtons[clickedRow][col]->setChecked(false);
            distriRadioButtons[clickedRow][col]->setStyleSheet(stylesheet_radioButtonOff);
        }
    }

    baseNo1UnitAdrress.clear();
    baseNo2UnitAdrress.clear();
    sendAllUnitAdrress.clear();
    QByteArray unitSts;
    for(int i = 0; i < maxUnitNum; i++) {
        for(int j = 0; j < DISTRI_COUNT; j++) {
            if(distriRadioButtons[i][j]->isChecked()) {
                if(j == BASE_NO1) {
                    qDebug() << "distriRadioButtons 1";
                    baseNo1UnitAdrress.append({i, unitAdrress[i]});
                    unitSts.append(char(0));
                }
                else if(j == BASE_NO2) {
                    qDebug() << "distriRadioButtons 2";
                    baseNo2UnitAdrress.append({i, unitAdrress[i]});
                    unitSts.append(char(1));
                }
                else {
                    qDebug() << "distriRadioButtons NO";
                    unitSts.append(char(2));
                }
            }
        }
    }
    QByteArray tmp = viscoctrl->getCmdDistriSetting(baseUnitNo, unitSts);
    unsigned char cmd[13];
    for (int i = 0; i < tmp.size(); ++i) {
        cmd[i] = static_cast<unsigned char>(tmp[i]);
    }
    qDebug() << "getCmdDistriSetting" << tmp.size() << tmp.toHex();
    unsigned long long sendAdreess;
    if(baseUnitNo == BASE_NO1) sendAdreess = baseAdrress[BASE_NO2];
    else sendAdreess = baseAdrress[BASE_NO1];
    int frmSize = XBee::Xbee_MakeFrameTrnsRq(ucTxRfData, sendAdreess, cmd, 13);
    QByteArray sendByteArray = QByteArray(reinterpret_cast<const char*>(ucTxRfData), frmSize);
    qDebug() << "getCmdDistriSetting" << sendAdreess << sendByteArray.size() << sendByteArray.toHex();
    trySendSerialData(OpeDistri, sendByteArray);

    //一括設定時の送信先ユニットアドレスを更新
    if(baseUnitNo == BASE_NO1) sendAllUnitAdrress = baseNo1UnitAdrress;
    else sendAllUnitAdrress = baseNo2UnitAdrress;
    // if(baseNo1UnitAdrress.size() != 0) qDebug() << "baseNo1UnitAdrress" << baseNo1UnitAdrress[0].unitNo << baseNo1UnitAdrress[0].adrress;
    // if(baseNo2UnitAdrress.size() != 0) qDebug() << "baseNo2UnitAdrress" << baseNo2UnitAdrress[0].unitNo << baseNo2UnitAdrress[0].adrress;
    // qDebug() << "sendAllUnitAdrress" << sendAllUnitAdrress.size();

}
#endif

void MainWindow::on_DistriButtonClicked()
{
    qDebug() << "on_DistriButtonClicked" << unitSts;

    // ステップA: 現在の画面上の選択状態を取得して配列化
    std::vector<int> currentStates(maxUnitNum);
    for (int row = 0; row < maxUnitNum; ++row) {
        // デフォルトは未使用扱いにしておく
        currentStates[row] = DISTRI_NOUSE;

        // その行でどれが選択されているか探す
        for (int col = 0; col < DISTRI_COUNT; ++col) {
            if (distriRadioButtons[row][col]->isChecked()) {
                currentStates[row] = col;
                break;
            }
        }
    }

    // ステップB: 全ボタンについて「もし押したらどうなる？」をシミュレーション
    for (int row = 0; row < maxUnitNum; ++row) {
        for (int col = 0; col < DISTRI_COUNT; ++col) {
            QPushButton* targetBtn = distriRadioButtons[row][col];

            //ボタンアイコン更新
            if (targetBtn->isChecked()) {
                targetBtn->setStyleSheet(stylesheet_radioButtonOn);
                if(col == baseUnitNo) {
                    distriUnitNoList[row]->setStyleSheet(stylesheet_distriUnitNoLabelOn);
                    unitGroupBox[row][0]->show();
                    unitGroupBox[row][1]->show();
                    settingUnitNoButtonList[row]->show();
                }
                else if(col ==  DISTRI_NOUSE) {
                    distriUnitNoList[row]->setStyleSheet(stylesheet_distriUnitNoLabelNoUse);
                    unitGroupBox[row][0]->hide();
                    unitGroupBox[row][1]->hide();
                    settingUnitNoButtonList[row]->hide();
                }
                else {
                    distriUnitNoList[row]->setStyleSheet(stylesheet_distriUnitNoLabelOff);
                    unitGroupBox[row][0]->hide();
                    unitGroupBox[row][1]->hide();
                    settingUnitNoButtonList[row]->hide();
                }
            } else {
                targetBtn->setStyleSheet(stylesheet_radioButtonOff);
            }
            if (col == DISTRI_NOUSE) { // 未使用ボタン
                targetBtn->setEnabled(true);
            } else if (targetBtn->isChecked()) {
                targetBtn->setEnabled(true); // 選択中のものは常に有効
            } else {
                // 仮想シミュレーション
                std::vector<int> testStates = currentStates;
                testStates[row] = col;
                targetBtn->setEnabled(isValidDistriPattern(testStates));
            }
        }
    }
    baseNo1UnitAdrress.clear();
    baseNo2UnitAdrress.clear();
    unitSts.clear();
    for(int i = 0; i < maxUnitNum; i++) {
        for(int j = 0; j < DISTRI_COUNT; j++) {
            if(distriRadioButtons[i][j]->isChecked()) {
                if(j == BASE_NO1) {
                    qDebug() << "distriRadioButtons 1";
                    baseNo1UnitAdrress.append({i, unitAdrress[i]});
                    unitSts.append(char(0));
                }
                else if(j == BASE_NO2) {
                    qDebug() << "distriRadioButtons 2";
                    baseNo2UnitAdrress.append({i, unitAdrress[i]});
                    unitSts.append(char(1));
                }
                else {
                    qDebug() << "distriRadioButtons NO";
                    unitSts.append(char(2));
                }
            }
        }
    }
    // //設定結果を相手の親機に送信
    // sendDistriSetting(unitSts);
    // //パラメータ読み出し中に変更した場合は、最初のユニットから読み出し直す

    // //一括設定時の送信先ユニットアドレスを更新
    // if(baseUnitNo == BASE_NO1) sendAllUnitAdrress = baseNo1UnitAdrress;
    // else sendAllUnitAdrress = baseNo2UnitAdrress;
    // useUnitAdrress = baseNo1UnitAdrress + baseNo2UnitAdrress;

    // for(int i = 0; i < sendAllUnitAdrress.size(); ++i) qDebug() << "sendAllUnitAdrress" << sendAllUnitAdrress[i].unitNo << sendAllUnitAdrress[i].adrress;
    // for(int i = 0; i < useUnitAdrress.size(); ++i) qDebug() << "useUnitAdrress" << useUnitAdrress[i].unitNo;

    // if(baseNo1UnitAdrress.size() != 0) qDebug() << "baseNo1UnitAdrress" << baseNo1UnitAdrress[0].unitNo << baseNo1UnitAdrress[0].adrress;
    // if(baseNo2UnitAdrress.size() != 0) qDebug() << "baseNo2UnitAdrress" << baseNo2UnitAdrress[0].unitNo << baseNo2UnitAdrress[0].adrress;
    // qDebug() << "sendAllUnitAdrress" << sendAllUnitAdrress.size();

}


void MainWindow::on_SettingUnitNoBtn_Unit1_clicked()
{
    setSystemSubPage(SystemSubPage::PAGE_NO1);
}


void MainWindow::on_SettingUnitNoBtn_Unit2_clicked()
{
    setSystemSubPage(SystemSubPage::PAGE_NO2);
}


void MainWindow::on_SettingUnitNoBtn_Unit3_clicked()
{
    setSystemSubPage(SystemSubPage::PAGE_NO3);
}


void MainWindow::on_SettingUnitNoBtn_Unit4_clicked()
{
    setSystemSubPage(SystemSubPage::PAGE_NO4);
}


void MainWindow::on_SettingUnitNoBtn_Unit5_clicked()
{
    setSystemSubPage(SystemSubPage::PAGE_NO5);
}


void MainWindow::on_SettingUnitNoBtn_Unit6_clicked()
{
    setSystemSubPage(SystemSubPage::PAGE_NO6);
}


void MainWindow::on_SettingUnitNoBtn_Unit7_clicked()
{
    setSystemSubPage(SystemSubPage::PAGE_NO7);
}


void MainWindow::on_SettingUnitNoBtn_Unit8_clicked()
{
    setSystemSubPage(SystemSubPage::PAGE_NO8);
}


// void MainWindow::on_SettingUnitNoBtn_Unit9_clicked()
// {
//     setSystemSubPage(SystemSubPage::PAGE_NO9);
// }


// void MainWindow::on_SettingUnitNoBtn_Unit10_clicked()
// {
//     setSystemSubPage(SystemSubPage::PAGE_NO10);
// }


void MainWindow::on_SettingUnitNoBtn_Top_clicked()
{
    setSystemSubPage(SystemSubPage::PAGE_TOP);
}


// void MainWindow::on_TestBtn_LedRed_clicked(bool checked)
// {
// #ifndef DEV_ENV
//     CmInputUP(&testSigData);
//     if(checked) CmOutputUP(testSigData | 0x04);
//     else CmOutputUP(testSigData & 0xFB);
// #endif
// }


// void MainWindow::on_TestBtn_LedYellow_clicked(bool checked)
// {
// #ifndef DEV_ENV
//     CmInputUP(&testSigData);
//     if(checked) CmOutputUP(testSigData | 0x02);
//     else CmOutputUP(testSigData & 0xFD);
// #endif
// }


// void MainWindow::on_TestBtn_LedGreen_clicked(bool checked)
// {
// #ifndef DEV_ENV
//     CmInputUP(&testSigData);
//     if(checked) CmOutputUP(testSigData | 0x01);
//     else CmOutputUP(testSigData & 0xFE);
// #endif
// }


// void MainWindow::on_TestBtn_Buzzer_pressed()
// {
// #ifndef DEV_ENV
//     CmInputUP(&testSigData);
//     CmOutputUP(testSigData | 0x08);
// #endif
// }


// void MainWindow::on_TestBtn_Buzzer_released()
// {
// #ifndef DEV_ENV
//     CmInputUP(&testSigData);
//     CmOutputUP(testSigData & 0xF7);
// #endif
// }


void MainWindow::on_SettingItemDescriptBtn_All_clicked()
{
    SettingItemDescription *dlg = nullptr;

    dlg = new SettingItemDescription(this);
    dlg->setAttribute(Qt::WA_DeleteOnClose); // 閉じたら自動削除

    MonitoringValue val;
    val.viscosityUpper = monitorSettingLEUnitList[UNIT_ALL][VISCOSITY_UPPER_LE]->text().toDouble();
    val.viscosityLower = monitorSettingLEUnitList[UNIT_ALL][VISCOSITY_LOWER_LE]->text().toDouble();
    val.solventRefillCount = monitorSettingLEUnitList[UNIT_ALL][SOLVENT_REFILL_LE]->text().toDouble();
    val.inkRefillCount = monitorSettingLEUnitList[UNIT_ALL][INK_REFILL_LE]->text().toDouble();
    val.solventSplyShrtgTime = monitorSettingLEUnitList[UNIT_ALL][SOLVENT_SPLYSHRTG_LE]->text().toDouble();
    val.solventSplyOverTime = monitorSettingLEUnitList[UNIT_ALL][SOLVENT_SPLYOVER_LE]->text().toDouble();
    val.solventSplyOverCount = monitorSettingLEUnitList[UNIT_ALL][SOLVENT_SPLYOVER_REFILL_LE]->text().toDouble();
    dlg->setMonitoringValue(val);

    dlg->exec(); // モーダル表示
}


void MainWindow::on_SettingItemDescriptBtn_Unit_clicked()
{
    SettingItemDescription *dlg = nullptr;

    dlg = new SettingItemDescription(this);
    dlg->setAttribute(Qt::WA_DeleteOnClose); // 閉じたら自動削除

    MonitoringValue val;
    val.viscosityUpper = monitorSettingLEUnitList[selectdUnit][VISCOSITY_UPPER_LE]->text().toDouble();
    val.viscosityLower = monitorSettingLEUnitList[selectdUnit][VISCOSITY_LOWER_LE]->text().toDouble();
    val.solventRefillCount = monitorSettingLEUnitList[selectdUnit][SOLVENT_REFILL_LE]->text().toDouble();
    val.inkRefillCount = monitorSettingLEUnitList[selectdUnit][INK_REFILL_LE]->text().toDouble();
    val.solventSplyShrtgTime = monitorSettingLEUnitList[selectdUnit][SOLVENT_SPLYSHRTG_LE]->text().toDouble();
    val.solventSplyOverTime = monitorSettingLEUnitList[selectdUnit][SOLVENT_SPLYOVER_LE]->text().toDouble();
    val.solventSplyOverCount = monitorSettingLEUnitList[selectdUnit][SOLVENT_SPLYOVER_REFILL_LE]->text().toDouble();
    dlg->setMonitoringValue(val);

    dlg->exec(); // モーダル表示（または dlg->show() でモデルレス）
}


// void MainWindow::on_SettingItemDescriptBtn_clicked()
// {
//     QDialog *dlg = nullptr;

//     dlg = new SettingItemDescription(this);

//     dlg->setAttribute(Qt::WA_DeleteOnClose); // 閉じたら自動削除
//     dlg->exec(); // モーダル表示（または dlg->show() でモデルレス）
// }


void MainWindow::on_ChangeSettingBtn_Unit1_clicked()
{
    selectdUnit = UnitNo::UNIT_NO1;
    showSettingSpValue(false);
}


void MainWindow::on_ChangeSettingBtn_Unit2_clicked()
{
    selectdUnit = UnitNo::UNIT_NO2;
    showSettingSpValue(false);
}


void MainWindow::on_ChangeSettingBtn_Unit3_clicked()
{
    selectdUnit = UnitNo::UNIT_NO3;
    showSettingSpValue(false);
}


void MainWindow::on_ChangeSettingBtn_Unit4_clicked()
{
    selectdUnit = UnitNo::UNIT_NO4;
    showSettingSpValue(false);

}


void MainWindow::on_ChangeSettingBtn_Unit5_clicked()
{
    selectdUnit = UnitNo::UNIT_NO5;
    showSettingSpValue(false);
}


void MainWindow::on_ChangeSettingBtn_Unit6_clicked()
{
    selectdUnit = UnitNo::UNIT_NO6;
    showSettingSpValue(false);
}


void MainWindow::on_ChangeSettingBtn_Unit7_clicked()
{
    selectdUnit = UnitNo::UNIT_NO7;
    showSettingSpValue(false);
}


void MainWindow::on_ChangeSettingBtn_Unit8_clicked()
{
    selectdUnit = UnitNo::UNIT_NO8;
    showSettingSpValue(false);
}


// void MainWindow::on_ChangeSettingBtn_Unit9_clicked()
// {
//     selectdUnit = UnitNo::UNIT_NO9;
//     showSettingSpValue(false);
// }


// void MainWindow::on_ChangeSettingBtn_Unit10_clicked()
// {
//     selectdUnit = UnitNo::UNIT_NO10;
//     showSettingSpValue(false);
// }


void MainWindow::on_ChangeSettingBtn_Selected_All_clicked()
{
    showSettingSpValue(true);
}



void MainWindow::on_ChangeSettingBtn_Selected_Unit_clicked()
{
    showSettingSpValue(false);
}


void MainWindow::on_GraphSettingConfirmBtn_Unit_clicked()
{
    // qDebug() << "on_GraphSettingConfirmBtn_Unit_clicked" << graphSettingUnitList[0][GRAPH_XRANGE]->text();
    showConfirmDialog(TEXT_DIALOG_DEVICESET, [this]() {
        this->determineGraphUnitSetting();
    },
                      true);
}


void MainWindow::on_GraphSettingConfirmBtn_All_clicked()
{
    // qDebug() << "on_GraphSettingConfirmBtn_All_clicked" << graphSettingUnitList[0][GRAPH_XRANGE]->text();
    showConfirmDialog(TEXT_DIALOG_DEVICESET, [this]() {
        this->determineGraphAllSetting();
    },
                      true);
}


void MainWindow::on_SettingConfirmBtn_Unit_clicked()
{
    showConfirmDialog(TEXT_DIALOG_DEVICESET, [this]() {
        this->determineDeviceUnitSetting(false);
    },
                      true);
}


void MainWindow::on_SettingConfirmBtn_All_clicked()
{
    showConfirmDialog(TEXT_DIALOG_DEVICESET, [this]() {
        this->determineDeviceAllSetting();
    },
                      true);
}


void MainWindow::on_StopBtn_Unit_clicked()
{
    if(allPara[selectdUnit][PARA_ADRS_PUMPSTOP] == 0) {
        showConfirmDialog(TEXT_DIALOG_PUMPSTOP_2, [this]() {
        },
        false);
    }
    else {
        showConfirmDialog(TEXT_DIALOG_PUMPSTOP_1, [this]() {
            this->sendStopUnitCmd();
        },
        true);
    }
}

void MainWindow::on_StopBtn__All_clicked()
{
    showConfirmDialog(TEXT_DIALOG_PUMPSTOP_1, [this]() {
        this->sendStopAllCmd();
    },
                      true);
}


void MainWindow::on_fileSaveBtn_clicked()
{
    QString productName = ui->productNameInputLE->text();
    if (productName.isEmpty()) {
        qDebug() << "製品名が空です。";
        return;
    }
    // 2. ファイル名に使えない禁止文字を除去・置換（OS対策）
    // Windows等の禁止文字: \ / : * ? " < > |
    QString safeFileName = productName;
    safeFileName.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");

    // 3. ファイルパスの作成 (例: data/製品名.json)
    QString filePath = FILEPATH_SAVEFILE + QString("%1.json").arg(safeFileName);

    // 4. 保存処理を実行
    bool result = saveDataToFile(filePath, productName);

    if(true == result) {

    }
}


void MainWindow::on_fileReadBtn_clicked()
{
    if (m_selectedSettingFilePath.isEmpty()) return;
    showConfirmDialog(TEXT_DIALOG_FILEREAD, [this]() {
        readSelectedFile();
    },
                      true);
}


void MainWindow::on_fileDeleteBtn_clicked()
{
    if (m_selectedSettingFilePath.isEmpty()) return;
    showConfirmDialog(TEXT_DIALOG_FILEDLT, [this]() {
        deleteSettingFile();
    },
                      true);
}


void MainWindow::on_appEndBtn_clicked()
{
    showConfirmDialog(TEXT_DIALOG_APPEND, [this]() {
#ifndef DEV_ENV
    CmOutputUP(0x0000);
#endif
        this->close();
    },
                      true);
}


void MainWindow::on_paraSettingBtn_clicked()
{
#if 1
    inputPasscode(0);
#else
    ui->stackedWidget_System_Main->setCurrentIndex(1);
#endif
}


void MainWindow::on_deviceResetBtn_clicked()
{
#if 1
    inputPasscode(1);
#else
    setSystemSubPage(SystemSubPage::PAGE_RESET);
#endif
}


void MainWindow::on_DistriConfirmBtn_clicked()
{
    showConfirmDialog(TEXT_DIALOG_DEVICESET, [this]() {
        confirmDistriSetting();
    },
                      true);

}

