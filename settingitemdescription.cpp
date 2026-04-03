#include "settingitemdescription.h"
#include "ui_settingitemdescription.h"

SettingItemDescription::SettingItemDescription(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::SettingItemDescription)
{
    ui->setupUi(this);

    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);

    QRect parentRect = parentWidget()->geometry();
    move(parentRect.center() - rect().center());
}

SettingItemDescription::~SettingItemDescription()
{
    delete ui;
}

void SettingItemDescription::setMonitoringValue(const MonitoringValue &val)
{
    ui->ViscosityUpperLB->setText(QString::number(val.viscosityUpper));
    ui->ViscosityLowerLB->setText(QString::number(val.viscosityLower));
    ui->SolventSupplyCountLB->setText(QString::number(val.solventRefillCount * 10));
    ui->PulsationCountLB->setText(QString::number(val.inkRefillCount * 100));
    ui->SplyShrtgMntrTimeLB->setText(QString::number(val.solventSplyShrtgTime));
    ui->SplyOverMntrTimeLB->setText(QString::number(val.solventSplyOverTime));
    ui->SolventSplyOverCntLB->setText(QString::number(val.solventSplyOverCount));
}

void SettingItemDescription::on_CloseBtn_clicked()
{
    this->close();
}

