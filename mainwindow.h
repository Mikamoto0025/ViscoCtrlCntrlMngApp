#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QEvent>
#include <QRadioButton>
#include <QPushButton>
#include <QTableView>
#include <QStandardItemModel>
#include <QGroupBox>
#include <QSettings>
#include <QTimer>

#include "serialworker.h"
#include "xbee.h"
#include "viscositycontrol.h"
#include "settingitemdescription.h"
#include "settingspvalue.h"
#include "selectcolordialog.h"
#include "color_style.h"
#include "color_util.h"
#include "label_util.h"
#include "libs/qcustomplot/qcustomplot.h"
#ifndef DEV_ENV
#include "ifcpmgr.h"
#endif

// #define DEBUG_ON

class SerialWorker;
class QThread;

#define APP_VER "01.01.N08.0000"

#define FILEPATH_CONFIG     "/data/config.ini"
#define FILEPATH_PARAMETER  "/data/parameters.json"
#define FILEPATH_SETTINGDEF "/data/settingUnitDef.json"
#define FILEPATH_BACKUP     "D:/data/backup.ini"
#define FILEPATH_SAVEFILE   "D:data/savefile/"
#define FILEPATH_LOADSAVEFILE   "D:/data/savefile/"

#define BACKUP_ITEM_SP          "SP"
#define BACKUP_ITEM_UNITNO      "UnitNo"
#define BACKUP_ITEM_GRAPHY      "GraphY"
#define BACKUP_ITEM_GRAPHX      "GraphX"
#define BACKUP_ITEM_SLVSPLYTIME "SlvSplyTimeLE"
#define BACKUP_ITEM_VISCCB      "ViscCB"
#define BACKUP_ITEM_SLVRFLCB    "SlvntRfllCB"
#define BACKUP_ITEM_INKRFLCB    "InkRfllCB"
#define BACKUP_ITEM_SLVSHRTGCB  "SlvntShrtgCB"
#define BACKUP_ITEM_SLVOVERCB   "SlvntOverCB"
#define BACKUP_ITEM_VISCUPPER   "ViscUpperLE"
#define BACKUP_ITEM_VISCLOWER   "ViscLowerLE"
#define BACKUP_ITEM_SLVRFLCNT   "SlvRflCntLE"
#define BACKUP_ITEM_INKRFLCNT   "InkRflCntLE"
#define BACKUP_ITEM_SLVSHRTTIME "SlvShrtTimeLE"
#define BACKUP_ITEM_SLVOVERTIME "SlvOverTimeLE"
#define BACKUP_ITEM_SLVSPLYCNT  "SlvSplyCntLE"

#define TEXT_DIALOG_DEVICESET   "設定内容を確定してよろしいですか"
#define TEXT_DIALOG_APPEND      "アプリを終了してよろしいですか"
#define TEXT_DIALOG_PUMPSTOP_1  "ポンプを停止してよろしいですか"
#define TEXT_DIALOG_PUMPSTOP_2  "ポンプは現在停止中です"
#define TEXT_DIALOG_FILEREAD    "選択中の設定を読み出しますか"
#define TEXT_DIALOG_FILEDLT     "選択中の設定を削除しますか"
#define TEXT_DIALOG_DISTRI      "現在の振分設定と異なります\n設定内容を確認してください\n使用ユニット："
#define TEXT_DIALOG_RFLSLV      "溶剤の補充が完了しましたか"
#define TEXT_DIALOG_RFLINK      "インキの補充が完了しましたか"
#define TEXT_DIALOG_RFLSLV_WAIT "溶剤の補充が完了しましたか"
#define TEXT_DIALOG_RFLINK_WAIT "インキの補充が完了しましたか"
#define TEXT_DIALOG_RESET_1     "粘コンをリセットしますか  対象ユニット："
#define TEXT_DIALOG_RESET_2     "リセット後は粘コンを再起動してください"
#define TEXT_DIALOG_NO1ENA      "集中監視モニタ（親機）No1から応答がありません\nNo1側が起動しているか確認してください"

#define TIME_READ_ALLPARA   15000
#define TIME_WAIT_READRES   3000
#define TIME_WAIT_WRITERES  3000
#define TIME_WAIT_PINGRES   500
#define TIME_WAIT_NO1ENA    30000
#define TIME_AVG_READRES    600
#define TIME_AVG_WRITERES   400
#define TIME_EXTND_WRITERES 6000
#define CMD_RESEND_COUNT    3
#define ALL_PARAMETER_NUM   100
#define DATA_PARAMETER_SIZE  3
#define GRAPH_TIME_MAX      500

// 1ユニット分の設定情報
struct UnitConfig {
    int unitNo;
    QString sp;
    QString graphY;
    QString graphX;
    QString slvSplyTimeLE;
    bool viscoCB;
    bool slvRflCB;
    bool inkRflCB;
    bool slvSplyShrtCB;
    bool slvSplyOverCB;
    QString viscUpperLE;
    QString viscLowerLE;
    QString slvRflCntLE;
    QString inkRflCntLE;
    QString slvShrtTimeLE;
    QString slvOverTimeLE;
    QString slvSplyCntLE;
};

// 製品全体のデータ（ヘッダー情報 + ユニットリスト）
struct ProductData {
    QString productName;
    QString saveDate;
    QString printingNumber;
    QList<UnitConfig> units;
};

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    enum class Page {
        IDX_ALLMONITOR = 0,
        IDX_UNITSET,
        IDX_ALLSET,
        IDX_DISTRI,
        IDX_ERR,
        IDX_SETTING,
        IDX_SYSTEM,
        IDX_PAGECOUNT
    };

    //viscositycontrol.hのUNIT_COUNT_VCも変更必要
    enum UnitNo {
        UNIT_NO1 = 0,
        UNIT_NO2,
        UNIT_NO3,
        UNIT_NO4,
        UNIT_NO5,
        UNIT_NO6,
        UNIT_NO7,
        UNIT_NO8,
        UNIT_COUNT,
        UNIT_NO9,
        UNIT_NO10,
        UNIT_ALL = 10
    };
    enum BaseNo {
        BASE_NO1 = 0,
        BASE_NO2,
        BASE_COUNT
    };
    enum DistriNo {
        DISTRI_NO1 = 0,
        DISTRI_NO2,
        DISTRI_NOUSE,
        DISTRI_COUNT
    };
    enum class SystemSubPage {
        PAGE_TOP = 0,
        PAGE_RESET,
        PAGE_NO1,
        PAGE_NO2,
        PAGE_NO3,
        PAGE_NO4,
        PAGE_NO5,
        PAGE_NO6,
        PAGE_NO7,
        PAGE_NO8,
        PAGE_NO9,
        PAGE_NO10,
        PAGE_COUNT
    };

    enum CalibType {
        CAL_SP = 0,
        CAL_PLS,
        CAL_COUNT
    };

    enum MonitorLampType {
        IN_LAMP = 0,
        OUT_LAMP,
        ALM_LAMP,
        COMM_LAMP,
        ERR_LAMP,
        LAMP_COUNT
    };

    enum ErrMonitorCBType {
        VISCOSITY_CB,
        SOLVENT_REFILL_CB,
        INK_REFILL_CB,
        SOLVENT_SPLYSHRTG_CB,
        SOLVENT_SPLYOVER_CB,
        ERRMONITR_COUNT_CB
    };

    enum ErrMonitorLEType {
        VISCOSITY_UPPER_LE,
        VISCOSITY_LOWER_LE,
        SOLVENT_REFILL_LE,
        INK_REFILL_LE,
        SOLVENT_SPLYSHRTG_LE,
        SOLVENT_SPLYOVER_LE,
        SOLVENT_SPLYOVER_REFILL_LE,
        ERRMONITR_COUNT_LE
    };

    enum GraphSettingType {
        GRAPH_YRANGE,
        GRAPH_XRANGE,
        GRAPH_SPECIFIED_UPPER,
        GRAPH_SPECIFIED_LOWER,
        GRAPHSETTYPE_COUNT
    };

    void setScreenPage(Page idx);
    void setUnitSettingScreen(UnitNo unitNo);
    void setSystemSubPage(SystemSubPage idx);

signals:
    void setCurrentSpValueSignal(QByteArray val);
    void setMonitoringValueSignal(double &val);

private:
    Ui::MainWindow *ui;
    QVector<QLabel*> printColorLabelList;
    QVector<QLabel*> overallMonitorSpLabelList;
    QVector<QPushButton*> unitNoButtonList;
    QVector<QPushButton*> settingUnitNoButtonList;
    QVector<QPushButton*> RefillSolventButtonList;
    QVector<QPushButton*> RefillInkButtonList;
    QVector<QPushButton*> ResetButtonList;
    static const std::unordered_map<Page, QString> pageLabelMap;
    static const std::unordered_map<UnitNo, QString> unitNoLabelMap;
    QVector<QVector<QPushButton*>> distriRadioButtons;
    QVector<QVector<QGroupBox*>> unitGroupBox;
    QVector<QLabel*> inLampLabelList;
    QVector<QLabel*> outLampLabelList;
    QVector<QLabel*> almLampLabelList;
    QVector<QLabel*> comLampLabelList;
    QVector<QLabel*> errLampLabelList;
    QVector<QLabel*> pvValueLabelList;
    QVector<QLabel*> spValueLabelList;
    QVector<QLabel*> distriUnitNoList; // 振り分けユニットNo
    QVector<QLabel*> viscoMntrLampList;
    QVector<QLabel*> solveRefillMntrLampList;
    QVector<QLabel*> inkRefillMntrLampList;
    QVector<QLabel*> solveSplyShortMntrLampList;
    QVector<QLabel*> solveSplyOverMntrLampList;
    QVector<QLabel*> commMntrLampList;
    QVector<QWidget*> viscoGraphList;
    QVector<QCustomPlot*> graphPlots;
    QCustomPlot* graphPlots_Selected;
    QCustomPlot* graphPlots_All;
    QVector<QCPItemLine*> spLineList;
    QVector<QCPItemLine*> upperLineList;
    QVector<QCPItemLine*> lowerLineList;
    QCPItemLine* spLine_Selected;
    QCPItemLine* upperLine_Selected;
    QCPItemLine* lowerLine_Selected;
    QCPItemLine* spLine_All;
    QCPItemLine* upperLine_All;
    QCPItemLine* lowerLine_All;
    QVector<QVector<QLineEdit*>> unitParameterList; // ユニットパラメーター
    QVector<QVector<QLabel*>> monitorLampUnitList;
    QVector<QVector<QLineEdit*>> graphSettingUnitList;
    QVector<QLineEdit*> solventSupplyUnitList;
    QVector<QVector<QCheckBox*>> monitorSettingCBUnitList;
    QVector<QVector<QLineEdit*>> monitorSettingLEUnitList;
    QVector<QVector<QLabel*>> viscoCalibUnitList;
    QVector<QLabel*> pulseRateUnitList;

    int baseUnitNo = 0;   //親機振分番号(0=No1, 1=No2)
    QString comPortNum = "";
    QString passcord = "";
    void makeObjectList();
    void initSettingSaveTableView();
    void loadSaveSettingFile();
    ProductData loadProductFromJson(const QString &filePath);
    void initGraphSetting();
    void updateGraphRangeUnitSetting();
    void updateGraphRangeAllSetting();
    void updateGraphMonitorringLineUnitSetting();
    void updateGraphMonitorringLineAllSetting();
    void updateGraphSpLineUnitSetting();
    void updateGraphSpLineAllSetting();
    void backupGraphSetting(int unitNo);
    void backupDeviceSetting(int unitNo);
    void cancelGraphSetting(int unitNo);
    void cancelDeviceSetting(int unitNo);
    void reflectColorToUnitNoButton(QLabel* label, const QString& labelStyleSheet);
    QStandardItemModel *model;
    QSortFilterProxyModel *proxyModel;
    SerialWorker *serialworker;
    XBee *xbee;
    ViscosityControl *viscoctrl;
    QThread *workerThread;
    void loadConfig();
    void loadInitParameter();
    void loadBackupInfo();
    void saveBackupInfo();
    void saveDistrInfo();
    void saveGraphInfo(int unitNo);
    void saveDeviceInfo(int unitNo);
    int maxUnitNum;
    int distNo;
    unsigned long long unitAdrress[UNIT_COUNT];
    unsigned long long baseAdrress[BASE_COUNT];
    struct UnitAdressInfo
    {
        int   unitNo;
        unsigned long long adrress;
    };
    QVector<UnitAdressInfo> baseNo1UnitAdrress = {};
    QVector<UnitAdressInfo> baseNo2UnitAdrress = {};
    QVector<UnitAdressInfo> sendAllUnitAdrress = {};
    QVector<UnitAdressInfo> useUnitAdrress = {};
    quint64 readHexValue(QSettings &settings, const QString &key);
    void handleKeyboardVisibility(bool visible);
    int originalY = -1;
    int shiftedY = 0;
    bool lastKeyboardVisible = false;
    bool relocating = false;   // 再移動防止フラグ
    QTimer *readAllParaTimer;
    QTimer *waitReadParaResTimer;
    QTimer *waitWriteResTimer;
    QTimer *waitPingResTimer;
    QTimer *waitNo1EnaTimer;
    QTimer *testTimer;
    void disableUnitNo();
    int sendReadTargetUnit = 0;
    int resendReadCount = 0;
    int sendWriteTargetUnit = 0;
    int resendWriteCount = 0;
    int selectdUnit = UNIT_NO1;
    QQueue<QByteArray> sendQueue;
    enum CommState { Idle, WaitingResp };
    enum CmdType {UnitWrite, AllRead, AllWrite, WriteGW, ResponseGW, ReadGW, OpeDistri,
                  PingSend, PingRes, AllSpWrite,AllPumpStopWrite, AllDeviceWrite, AllSettingWrite};
    QQueue<CmdType> cmdQueue;
    CommState commState = Idle;
    void startReadAllParameter();
    void nextReadAllParameter();
    void sendReadAllParameter();
    void resendReadAllParameter();
    void receiveAllParameter(const int idx, const QByteArray &data);
    void sendAllparameterHeadToBaseNo2(const QByteArray &data, int size);
    void sendAllparameterMidEndToBaseNo2(const QByteArray &data, int size);
    void nextAllWrite();
    int convertCharToInt(const QByteArray &data);
    QElapsedTimer etRead;
    QElapsedTimer etPing;
    QElapsedTimer etWriteGW;
    void showSettingSpValue(bool all);
    int allPara[UNIT_COUNT][ALL_PARAMETER_NUM] = {};
    void sendSerialData(QByteArray &data);
    void trySendSerialData(CmdType type, QByteArray &data);
    void retrySendSerialData();
    void nextSendSerialData();
    int rcvAllParaSize = 0;
    QByteArray rcvBuffer;
    unsigned char writeAllCmd[100];
    int writeAllCmdSize = 0;
    void setGraphData(int unitNo, double pvVal, double spVal);
    double timeData = 0;
    QVector<QVector<double>> timeDataList;
    QVector<QVector<double>> pvValList;
    QVector<double> pvVal_Unit1;
    QVector<double> pvVal_Unit2;
    double testCount = 0;
    bool testUp = 0;
    QMap<QString, SettingDef> settingDefTable;
    void setSettingUnitPara(const QMap<QString, SettingDef> &para);
    double bk_GraphSetting[GRAPHSETTYPE_COUNT] = {};
    double bk_MonitoringLESetting[ERRMONITR_COUNT_LE] = {};
    bool bk_MonitoringCBSetting[ERRMONITR_COUNT_CB] = {};
    double bk_SolventSupplyTimeSetting = 0;
    double axisX[UNIT_COUNT] = {};
    double axisY[UNIT_COUNT] = {};
    QByteArray allSpVal;
    void updateDistriUnitSts(const QByteArray &data);
    void updateSendUnitAdrress();
    void addTableEntry(const QString &name, const QString &date, const QString &num);
    bool isValidDistriPattern(const std::vector<int>& states);
    void updateSpAllToUnit();
    void updateGraphAllToUnit();
    void updateSettingAllToUnit();
    void inputPasscode(int type);
    bool saveDataToFile(const QString &filePath, const QString &productName);
    bool ovrwrtDevicePreventFlag = false;
    bool ovrwrtGraphPreventFlag = false;
    bool ovrwrtSystemPreventFlag = false;
    int receiveReadParaUnitNo = 0;
    void clearWaitState();
    void determineGraphUnitSetting();
    void determineGraphAllSetting();
    void determineDeviceUnitSetting(bool all);
    void determineDeviceAllSetting();
    void showConfirmDialog(const QString &message, std::function<void()> yesActionFunc, bool noActionFlag);
    void showDistrDialog(const QByteArray &distr);
    void deleteSettingFile();
    QString m_selectedSettingFilePath;
    void readSelectedFile();
    void applySettingToUI(const QJsonObject &obj);
    void applyMonitorLamp(int unitNo);
    void sendStopUnitCmd();
    void sendStopAllCmd();
    void sendDeviceSettingUnitCmd(bool all);
    void sendDeviceSettingAllCmd();
    void clearUnitParaInfo(int unitNo);
    QByteArray sendPing();
    bool baseNo2InitBootFlag = true;
    bool baseNo2LostFlag = false;
    void sendRefillMonitorSolventOn(int unit);
    void sendRefillMonitorInkOn(int unit);
    void sendResetExe(int unit);
    bool receiveReadParaFlag = false;
    void extendTimer(QTimer* timer, int additionalMs);
    void setEnableAllWriteBtn(bool flag);
    void sendUnitEnable(int unitNo, bool ena);
    void changeUnitEnable(int unitNo, bool ena);
    bool errUnit[UNIT_COUNT] = {};
    bool errNo1 = false;
    void applyIndicatorLight();
    void sendDistriSetting(QByteArray unitSts);
    int fileApplyCount = 0;
    void checkFileApplyCount();
    QByteArray unitSts = {};
    QByteArray bk_unitSts = {};
    void hideAllUnit();
    void dialogReject();
    void confirmDistriSetting();
    bool changeDistriFlag = false;
    void myMessageOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg);
    void dequeueAllReadCmd();


private slots:
    void PingNgSlot(); //Debug
    void onRFDataReceived(const QByteArray &data);
    void onSerialErrorOccurred(const QString &error);   // エラー発生時
    void onMonitorSettingChanged(int unit, int type, bool checked);
    void onRefillMonitorSolventOn(int unit);
    void onRefillMonitorInkOn(int unit);
    void onResetExe(int unit);
    void onSettingUnitLineEditEditingFinished();
    void onParameterChanged(int unitIdx, int paramIdx);
    void changeLabelColor(QLabel* label);
    void changeSpValue(QLabel* label);
    void readAllParameterTimeout();
    void waitReadParaResTimeout();
    void waitWriteResTimeout();
    void waitPingResTimeout();
    void waitNo1EnaTimeout();
    void testTimeout();
    void setNewSpValueSlot(QByteArray val);
    void on_OverallMonitoringBtn_clicked();
    void on_AllUnitSettingBtn_clicked();
    void on_DistributionSettingBtn_clicked();
    void on_ErrorDetailsBtn_clicked();
    void on_SettingBtn_clicked();
    void on_SystemBtn_clicked();
    void on_UnitNoBtn_Unit1_clicked();
    void on_UnitNoBtn_Unit2_clicked();
    void on_UnitNoBtn_Unit3_clicked();
    void on_UnitNoBtn_Unit4_clicked();
    void on_UnitNoBtn_Unit5_clicked();
    void on_UnitNoBtn_Unit6_clicked();
    void on_UnitNoBtn_Unit7_clicked();
    void on_UnitNoBtn_Unit8_clicked();
    // void on_UnitNoBtn_Unit9_clicked();
    // void on_UnitNoBtn_Unit10_clicked();
    // void on_RadioButtonClicked();
    void on_DistriButtonClicked();
    void on_SettingUnitNoBtn_Unit1_clicked();
    void on_SettingUnitNoBtn_Unit2_clicked();
    void on_SettingUnitNoBtn_Unit3_clicked();
    void on_SettingUnitNoBtn_Unit4_clicked();
    void on_SettingUnitNoBtn_Unit5_clicked();
    void on_SettingUnitNoBtn_Unit6_clicked();
    void on_SettingUnitNoBtn_Unit7_clicked();
    void on_SettingUnitNoBtn_Unit8_clicked();
    // void on_SettingUnitNoBtn_Unit9_clicked();
    // void on_SettingUnitNoBtn_Unit10_clicked();
    void on_SettingUnitNoBtn_Top_clicked();
    // void on_TestBtn_LedRed_clicked(bool checked);
    // void on_TestBtn_LedYellow_clicked(bool checked);
    // void on_TestBtn_LedGreen_clicked(bool checked);
    // void on_TestBtn_Buzzer_pressed();
    // void on_TestBtn_Buzzer_released();
    void on_SettingItemDescriptBtn_All_clicked();
    void on_SettingItemDescriptBtn_Unit_clicked();
    void on_ChangeSettingBtn_Unit1_clicked();
    void on_ChangeSettingBtn_Unit2_clicked();
    void on_ChangeSettingBtn_Unit3_clicked();
    void on_ChangeSettingBtn_Unit4_clicked();
    void on_ChangeSettingBtn_Unit5_clicked();
    void on_ChangeSettingBtn_Unit6_clicked();
    void on_ChangeSettingBtn_Unit7_clicked();
    void on_ChangeSettingBtn_Unit8_clicked();
    // void on_ChangeSettingBtn_Unit9_clicked();
    // void on_ChangeSettingBtn_Unit10_clicked();
    void on_ChangeSettingBtn_Selected_All_clicked();
    void on_ChangeSettingBtn_Selected_Unit_clicked();
    void on_GraphSettingConfirmBtn_Unit_clicked();
    void on_GraphSettingConfirmBtn_All_clicked();
    void on_SettingConfirmBtn_Unit_clicked();
    void on_SettingConfirmBtn_All_clicked();
    void on_StopBtn_Unit_clicked();
    void on_StopBtn__All_clicked();
    void on_fileSaveBtn_clicked();
    void on_fileReadBtn_clicked();
    void on_fileDeleteBtn_clicked();
    void on_appEndBtn_clicked();
    void on_paraSettingBtn_clicked();
    void on_deviceResetBtn_clicked();
    void on_DistriConfirmBtn_clicked();

protected:
    // ← eventFilter をオーバーライドする宣言を追加
    bool eventFilter(QObject *obj, QEvent *event) override;

};
#endif // MAINWINDOW_H
