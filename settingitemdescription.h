#ifndef SETTINGITEMDESCRIPTION_H
#define SETTINGITEMDESCRIPTION_H

#include <QDialog>

struct MonitoringValue {
    double viscosityUpper;
    double viscosityLower;
    double solventRefillCount;
    double inkRefillCount;
    double solventSplyShrtgTime;
    double solventSplyOverTime;
    double solventSplyOverCount;
};

namespace Ui {
class SettingItemDescription;
}

class SettingItemDescription : public QDialog
{
    Q_OBJECT

public:
    explicit SettingItemDescription(QWidget *parent = nullptr);
    ~SettingItemDescription();
    void setMonitoringValue(const MonitoringValue &val);


private slots:
    void on_CloseBtn_clicked();

private:
    Ui::SettingItemDescription *ui;
};

#endif // SETTINGITEMDESCRIPTION_H
