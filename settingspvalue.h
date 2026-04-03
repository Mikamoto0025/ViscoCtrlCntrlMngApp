#ifndef SETTINGSPVALUE_H
#define SETTINGSPVALUE_H

#include <QDialog>

namespace Ui {
class SettingSpValue;
}

class SettingSpValue : public QDialog
{
    Q_OBJECT

public:
    explicit SettingSpValue(QWidget *parent = nullptr);
    ~SettingSpValue();

public slots:
    void setCurrentSpValueSlot(QByteArray val);

signals:
    void setNewSpValueSignal(QByteArray val);

private slots:
    void on_CloseBtn_clicked();
    void on_ConfirmBtn_clicked();

    void on_Plus_10_Btn_clicked();

    void on_Plus_1_Btn_clicked();

    void on_Plus_01_Btn_clicked();

    void on_Minus_10_Btn_clicked();

    void on_Minus_1_Btn_clicked();

    void on_Minus_01_Btn_clicked();

private:
    Ui::SettingSpValue *ui;

protected:
    // ← eventFilter をオーバーライドする宣言を追加
    bool eventFilter(QObject *obj, QEvent *event) override;
};

#endif // SETTINGSPVALUE_H
