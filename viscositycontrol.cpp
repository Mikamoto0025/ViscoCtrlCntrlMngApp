#include <QDebug>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

#include "viscositycontrol.h"
#include "mainwindow.h"


ViscosityControl::ViscosityControl() {}

QString RES_OK = "00";
QString RES_NONE = "01";
QString RES_COMERR = "02";
QString RES_WAIT = "03";
QString RES_NG = "04";
QString RES_PROHIBITED = "05";
const unsigned char CmdReadAllPara[] = {CMD_STX, '0', '1', 'R', '0', '0', '9', '9', CMD_ETX, CMD_CR};

int ViscosityControl::getTargetFvcNo(const QByteArray &data)
{
    if (data.size() < 2) {
        // データ不足の場合は 0 を返す（必要に応じてエラー処理に変更可）
        return 0;
    }

    // FVC番号が格納されている1番目と2番目のバイトを文字列に変換
    QString str;
    str.append(static_cast<char>(data[0]));
    str.append(static_cast<char>(data[1]));

    // 文字列を整数に変換
    bool ok = false;
    int value = str.toInt(&ok);

    if (!ok) {
        // 変換失敗時の処理（ここでは0を返す）
        return 0;
    }

    return value;
}

int ViscosityControl::getResResult(const QByteArray &data)
{
    if (data.size() < 2) {
        // データ不足の場合は 0 を返す（必要に応じてエラー処理に変更可）
        return -1;
    }

    // 終了コードが格納されている1番目と2番目のバイトを文字列に変換
    QString str;
    str.append(static_cast<char>(data[0]));
    str.append(static_cast<char>(data[1]));

    // 文字列を整数に変換
    // qDebug() << "getResResult" << str;
    if(str == RES_OK) return str.toInt();
    else if(str == RES_NONE) return str.toInt();
    else if(str == RES_COMERR) return str.toInt();
    else if(str == RES_WAIT) return str.toInt();
    else if(str == RES_NG) return str.toInt();
    else if(str == RES_PROHIBITED) return str.toInt();
    else return -2;
}

QVector<Parameter> ViscosityControl::loadParametersFromJson(const QString &filePath)
{
    QVector<Parameter> parameters;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "loadParametersFromJson err" << filePath;
        return parameters;
    }

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    QJsonArray arr = doc.array();

    for (const auto &v : arr) {
        QJsonObject obj = v.toObject();
        Parameter p;
        p.name = obj["name"].toString();
        p.defaultValue = obj["defaultValue"].toInt();
        p.value = p.defaultValue; // 初期値で初期化
        parameters.append(p);
    }
    return parameters;
}

QMap<QString, SettingDef> ViscosityControl::loadSettingDefFromJson(const QString &filePath)
{
    QMap<QString, SettingDef> settingPara;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "SettingDef.json open failed";
        return settingPara;
    }

    const auto doc = QJsonDocument::fromJson(file.readAll());
    const QJsonObject root = doc.object();
    settingPara.clear();

    for (auto it = root.begin(); it != root.end(); ++it) {
        if (!it.value().isObject()) continue;

        const QJsonObject obj = it.value().toObject();

        SettingDef d;
        d.type = obj.value("type").toString();
        d.min  = obj.value("min").toVariant();
        d.max  = obj.value("max").toVariant();
        d.def  = obj.value("default").toVariant();
        d.showSign  = obj.value("showSign").toBool(false);

        settingPara.insert(it.key(), d);
    }
    return settingPara;
}

const unsigned char* ViscosityControl::getCmdReadAllParameter()
{
    return CmdReadAllPara;
}

QByteArray ViscosityControl::getCmdSetSpValue(int unitNo, QByteArray val)
{
    if(val.size() < 3) return "";
    QByteArray cmd;
    if(unitNo == MainWindow::BASE_NO1) {
        cmd.append(CMD_STX);
        cmd.append("01");
    }
    else {
        cmd.append(CMD_STX_OPE_GW);
        cmd.append(QByteArray::number(unitNo).rightJustified(2, '0'));
    }
    cmd.append("W");
    cmd.append(QByteArray::number(PARA_ADRS_SP).rightJustified(2, '0'));
    cmd.append(val.at(0));
    cmd.append(val.at(1));
    cmd.append(val.at(2));
    cmd.append(CMD_ETX);
    cmd.append(CMD_CR);
    return cmd;
}

QByteArray ViscosityControl::getCmdDistriSetting(int baseNo, QByteArray val)
{
    QByteArray cmd;
    cmd.append(CMD_DISTRI_STX);
    cmd.append(baseNo);
    cmd.append(val);
    cmd.append(CMD_DISTRI_ETX);
    return cmd;
}

QByteArray ViscosityControl::getCmdPumpStop(int unitNo)
{
    QByteArray cmd;
    if(unitNo == MainWindow::BASE_NO1) {
        cmd.append(CMD_STX);
        cmd.append("01");
    }
    else {
        cmd.append(CMD_STX_OPE_GW);
        cmd.append(QByteArray::number(unitNo).rightJustified(2, '0'));
    }
    cmd.append("W");
    cmd.append(QByteArray::number(PARA_ADRS_PUMPSTOP).rightJustified(2, '0'));
    cmd.append("000");
    cmd.append(CMD_ETX);
    cmd.append(CMD_CR);
    return cmd;
}

QByteArray ViscosityControl::getCmdRefillSolvent(int unitNo)
{
    QByteArray cmd;
    if(unitNo == MainWindow::BASE_NO1) {
        cmd.append(CMD_STX);
        cmd.append("01");
    }
    else {
        cmd.append(CMD_STX_OPE_GW);
        cmd.append(QByteArray::number(unitNo).rightJustified(2, '0'));
    }
    cmd.append("W");
    cmd.append(QByteArray::number(PARA_ADRS_MNTR_REFILL_SOLVENT).rightJustified(2, '0'));
    cmd.append("001");
    cmd.append(CMD_ETX);
    cmd.append(CMD_CR);
    return cmd;
}

QByteArray ViscosityControl::getCmdRefillInk(int unitNo)
{
    QByteArray cmd;
    if(unitNo == MainWindow::BASE_NO1) {
        cmd.append(CMD_STX);
        cmd.append("01");
    }
    else {
        cmd.append(CMD_STX_OPE_GW);
        cmd.append(QByteArray::number(unitNo).rightJustified(2, '0'));
    }
    cmd.append("W");
    cmd.append(QByteArray::number(PARA_ADRS_MNTR_REFILL_INK).rightJustified(2, '0'));
    cmd.append("001");
    cmd.append(CMD_ETX);
    cmd.append(CMD_CR);
    return cmd;
}

QByteArray ViscosityControl::getCmdSetUnitSettings(int baseNo, int unitNo, const QVector<QLineEdit *> slvSplyList,
                                                   const QVector<QVector<QCheckBox *> > &mntrSetCBList,
                                                   const QVector<QVector<QLineEdit *> > &mntrSetLEList,
                                                   bool all)
{
    QString tmp;
    QByteArray cmd;
    int idx;
    if(baseNo == MainWindow::BASE_NO1) {
        cmd.append(CMD_STX);
        cmd.append("01");
        if(all == false) idx = unitNo;
        else idx = MainWindow::UNIT_ALL;
    }
    else {
        cmd.append(CMD_STX_OPE_GW);
        cmd.append(QByteArray::number(unitNo).rightJustified(2, '0'));
        //親機No2の場合はFVCのために+1されているため、ここで戻す
        if(all == false) idx = unitNo - 1;
        else idx = MainWindow::UNIT_ALL;
    }
    cmd.append("W");
    cmd.append(QByteArray::number(PARA_ADRS_SLVSPPLY).rightJustified(2, '0'));
    tmp = slvSplyList[idx]->text();
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    tmp = QString::number(mntrSetCBList[idx][MainWindow::VISCOSITY_CB]->isChecked());
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    qDebug() << "getCmdSetUnitSettings VISCOSITY_CB" << tmp.rightJustified(3, '0').toLatin1();
    tmp = mntrSetLEList[idx][MainWindow::VISCOSITY_UPPER_LE]->text();
    tmp.remove('.');
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    tmp = mntrSetLEList[idx][MainWindow::VISCOSITY_LOWER_LE]->text();
    tmp.remove('.');
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    cmd.append("000");  //溶剤補充監視監視時間は未使用
    tmp = mntrSetLEList[idx][MainWindow::SOLVENT_REFILL_LE]->text();
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    tmp = mntrSetLEList[idx][MainWindow::INK_REFILL_LE]->text();
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    tmp = mntrSetLEList[idx][MainWindow::SOLVENT_SPLYSHRTG_LE]->text();
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    tmp = mntrSetLEList[idx][MainWindow::SOLVENT_SPLYOVER_LE]->text();
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    tmp = mntrSetLEList[idx][MainWindow::SOLVENT_SPLYOVER_REFILL_LE]->text();
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    cmd.append(CMD_ETX);
    cmd.append(CMD_CR);
    return cmd;
}

QByteArray ViscosityControl::getCmdSetUnitSettingsAllInfo(int baseNo, int unitNo, const QLabel *sp, const QLineEdit *pump, const QVector<QLineEdit *> slvSplyList, const QVector<QVector<QCheckBox *> > &mntrSetCBList, const QVector<QVector<QLineEdit *> > &mntrSetLEList)
{
    QString tmp;
    QByteArray cmd;
    int idx;
    if(baseNo == MainWindow::BASE_NO1) {
        cmd.append(CMD_STX);
        cmd.append("01");
        idx = unitNo;
    }
    else {
        cmd.append(CMD_STX_OPE_GW);
        cmd.append(QByteArray::number(unitNo).rightJustified(2, '0'));
        idx = unitNo - 1;
    }
    cmd.append("W");
    cmd.append(QByteArray::number(PARA_ADRS_SP).rightJustified(2, '0'));
    tmp = sp->text();
    tmp.remove('.');
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    tmp = pump->text();
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    tmp = slvSplyList[idx]->text();
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    tmp = QString::number(mntrSetCBList[idx][MainWindow::VISCOSITY_CB]->isChecked());
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    qDebug() << "getCmdSetUnitSettingsAllInfo VISCOSITY_CB" << idx << mntrSetCBList[idx][MainWindow::VISCOSITY_CB]->isChecked() << tmp;
    tmp = mntrSetLEList[idx][MainWindow::VISCOSITY_UPPER_LE]->text();
    tmp.remove('.');
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    tmp = mntrSetLEList[idx][MainWindow::VISCOSITY_LOWER_LE]->text();
    tmp.remove('.');
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    cmd.append("000");  //溶剤補充監視監視時間は未使用
    tmp = mntrSetLEList[idx][MainWindow::SOLVENT_REFILL_LE]->text();
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    tmp = mntrSetLEList[idx][MainWindow::INK_REFILL_LE]->text();
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    tmp = mntrSetLEList[idx][MainWindow::SOLVENT_SPLYSHRTG_LE]->text();
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    tmp = mntrSetLEList[idx][MainWindow::SOLVENT_SPLYOVER_LE]->text();
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    tmp = mntrSetLEList[idx][MainWindow::SOLVENT_SPLYOVER_REFILL_LE]->text();
    cmd.append(tmp.rightJustified(3, '0').toLatin1());
    cmd.append(CMD_ETX);
    cmd.append(CMD_CR);
    return cmd;
}

QByteArray ViscosityControl::getCmdPing()
{
    QByteArray cmd;
    cmd.append(CMD_PING_STX);
    return cmd;

}

QByteArray ViscosityControl::getCmdReset(int unitNo)
{
    QByteArray cmd;
    if(unitNo == MainWindow::BASE_NO1) {
        cmd.append(CMD_STX);
        cmd.append("01");
    }
    else {
        cmd.append(CMD_STX_OPE_GW);
        cmd.append(QByteArray::number(unitNo).rightJustified(2, '0'));
    }
    cmd.append("W");
    cmd.append(QByteArray::number(PARA_ADRS_RESET).rightJustified(2, '0'));
    cmd.append("001");
    cmd.append(CMD_ETX);
    cmd.append(CMD_CR);
    return cmd;
}

QByteArray ViscosityControl::getCmdChangePara(int unitNo, int idx, int val)
{
    QByteArray cmd;
    if(unitNo == MainWindow::BASE_NO1) {
        cmd.append(CMD_STX);
        cmd.append("01");
    }
    else {
        cmd.append(CMD_STX_OPE_GW);
        cmd.append(QByteArray::number(unitNo).rightJustified(2, '0'));
    }
    cmd.append("W");
    cmd.append(QByteArray::number(idx).rightJustified(2, '0'));
    cmd.append(QByteArray::number(val).rightJustified(3, '0'));
    cmd.append(CMD_ETX);
    cmd.append(CMD_CR);
    return cmd;

}

QByteArray ViscosityControl::getCmdUnitEnable(int unitNo, bool ena)
{
    QByteArray cmd;
    cmd.append(CMD_UNIT_ENBL_STX);
    cmd.append(unitNo);
    cmd.append(ena);
    return cmd;
}

