#ifndef VISCOSITYCONTROL_H
#define VISCOSITYCONTROL_H

#include <QObject>
#include <QVariant>
#include <QLabel>
#include <QLineEdit>
#include <QCheckBox>

#define CMD_STX 0x02
#define CMD_STX_OPE_GW 0x04
#define CMD_STX_RSP_GW 0x05
#define CMD_ETX 0x03
#define CMD_CR 0x0D
#define CMD_DISTRI_STX 0xA5
#define CMD_DISTRI_ETX 0xA6
#define CMD_PING_STX 0xA7
#define CMD_UNIT_ENBL_STX 0xA8
#define CMD_RES_OK {0x30,0x30}
#define FLAME_HEADER_SIZE   5
#define ALL_PARAMETER_NUM   100
#define DATA_PARAMETER_SIZE  3
#define CMDSIZE_READALLPARA 10
#define ALL_SP_VALUE   "15.0"
#define UNIT_COUNT_VC   8

enum ParameterAdrress {
    //RESET
    PARA_ADRS_RESET = 30,
    //READ ONLY
    PARA_ADRS_IN = 56,
    PARA_ADRS_OUT,
    PARA_ADRS_ALM,
    PARA_ADRS_COM,
    PARA_ADRS_PV,
    PARA_ADRS_PLS,
    PARA_ADRS_CALSP,
    PARA_ADRS_CALPLS,
    PARA_ADRS_MNTR_PV,
    PARA_ADRS_MNTR_SLVRFLL,
    PARA_ADRS_MNTR_INKRFLL,
    PARA_ADRS_MNTR_SLVSHRT,
    PARA_ADRS_MNTR_SLVOVER,
    PARA_ADRS_MNTR_COMM,
    //READ/WRITE
    PARA_ADRS_SP = 80,
    PARA_ADRS_PUMPSTOP,
    PARA_ADRS_SLVSPPLY,
    PARA_ADRS_MNTR_PV_VALID,
    PARA_ADRS_MNTR_PV_UPPER,
    PARA_ADRS_MNTR_PV_LOWER,
    PARA_ADRS_MNTR_TIME_SLVRFLL,
    PARA_ADRS_MNTR_CNT_SLVRFLL,
    PARA_ADRS_MNTR_CNT_PLS,
    PARA_ADRS_MNTR_TIME_SLVSHRT,
    PARA_ADRS_MNTR_TIME_SLVOVER,
    PARA_ADRS_MNTR_CNT_SLVOVER,
    PARA_ADRS_MNTR_REFILL_SOLVENT,
    PARA_ADRS_MNTR_REFILL_INK,

};

enum CmdResResult {
    RSLT_OK = 0,
    RSLT_NONE,
    RSLT_COMERR,
    RSLT_WAIT,
    RSLT_NG,
    RSLT_PROHIBITED,
    RSLT_COUNT
};

struct Parameter {
    QString name;
    int defaultValue;
    int value;
};

struct SettingDef {
    QString type;
    QVariant min;
    QVariant max;
    QVariant def;
    bool showSign = false;
};

struct DistriSettingCmd {
    quint8  stx;
    quint8  baseNo;
    quint8  unitSts[UNIT_COUNT_VC];
    quint8  etx;
};

class ViscosityControl : public QObject
{
    Q_OBJECT
public:
    ViscosityControl();
    int getTargetFvcNo(const QByteArray &data);
    int getResResult(const QByteArray &data);
    QVector<Parameter> loadParametersFromJson(const QString &filePath);
    QMap<QString, SettingDef> loadSettingDefFromJson(const QString &filePath);
    const unsigned char* getCmdReadAllParameter();
    QByteArray getCmdSetSpValue(int unitNo, QByteArray val);
    QByteArray getCmdDistriSetting(int baseNo, QByteArray val);
    QByteArray getCmdPumpStop(int unitNo);
    QByteArray getCmdRefillSolvent(int unitNo);
    QByteArray getCmdRefillInk(int unitNo);
    QByteArray getCmdSetUnitSettings(
        int baseNo, int unitNo,
        const QVector<QLineEdit*> slvSplyList,
        const QVector<QVector<QCheckBox*>> &mntrSetCBList,
        const QVector<QVector<QLineEdit*>> &mntrSetLEList,
        bool all
        );
    QByteArray getCmdSetUnitSettingsAllInfo(
        int baseNo, int unitNo, const QLabel* sp, const QLineEdit* pump,
        const QVector<QLineEdit*> slvSplyList,
        const QVector<QVector<QCheckBox*>> &mntrSetCBList,
        const QVector<QVector<QLineEdit*>> &mntrSetLEList);
    QByteArray getCmdPing();
    QByteArray getCmdReset(int unitNo);
    QByteArray getCmdChangePara(int unitNo, int idx, int val);
    QByteArray getCmdUnitEnable(int unitNo, bool ena);

private:
};

#endif // VISCOSITYCONTROL_H
