#include "settingspvalue.h"
#include "ui_settingspvalue.h"
#include <QKeyEvent>
#include <QTimer>
#include <QApplication>
#include <QInputMethod>
#include <QIntValidator>

SettingSpValue::SettingSpValue(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::SettingSpValue)
{
    ui->setupUi(this);

    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_InputMethodEnabled, true);

    QPoint center = parent->geometry().center();

    // ダイアログのサイズ
    int w = this->width();
    int h = this->height();

    // 上半分の中央 → 中心Yを半分上へ
    int x = center.x() - w / 2;
    int y = center.y() - h / 2;
    // int y = center.y() - h / 2 - parent->height() / 8;

    this->move(x, y);
}

SettingSpValue::~SettingSpValue()
{
    delete ui;
}

void SettingSpValue::setCurrentSpValueSlot(QByteArray val)
{
    QString valStr;
    for(int i = 0; i < val.size(); i++) {
        valStr.append(val[i]);
    }
    if(val.length() == 2) {
        ui->SpTenDigitLabel->setText("0");
        ui->SpOneDigitLabel->setText(valStr.at(0));
        ui->SpDecimalDigitLabel->setText(valStr.at(1));
    }
    else if(val.length() == 3) {
        ui->SpTenDigitLabel->setText(valStr.at(0));
        ui->SpOneDigitLabel->setText(valStr.at(1));
        ui->SpDecimalDigitLabel->setText(valStr.at(2));
    }
    else {

    }
}

void SettingSpValue::on_CloseBtn_clicked()
{
    this->close();
}


void SettingSpValue::on_ConfirmBtn_clicked()
{
    // 小数点を削除して整数部分のみを扱う場合
    QString SpValue;
    SpValue.append(ui->SpTenDigitLabel->text());
    SpValue.append(ui->SpOneDigitLabel->text());
    SpValue.append(ui->SpDecimalDigitLabel->text());

    // QByteArrayに変換（文字列としてバイト列化）
    QByteArray byteArray = SpValue.toUtf8(); // char配列に変換
    qDebug() << "on_ConfirmBtn_clicked" << SpValue << byteArray;

    emit setNewSpValueSignal(byteArray);
    this->close();
}

bool SettingSpValue::eventFilter(QObject *obj, QEvent *event)
{
    // if (obj == ui->SpValueLE && event->type() == QEvent::KeyPress)
    // {
    //     QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
    //     if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
    //         ui->CloseBtn->setFocus();
    //         QInputMethod *im = QApplication::inputMethod();
    //         im->hide();  // VirtualKeyboard を非表示にする
    //         return true; // イベントを消費、ダイアログに伝えない
    //     }
    // }
    return QDialog::eventFilter(obj, event);
}


void SettingSpValue::on_Plus_10_Btn_clicked()
{
    int sp = ui->SpTenDigitLabel->text().toInt();
    if(sp < 9) {
        ui->SpTenDigitLabel->setText(QString::number(sp + 1));
    }
    else {
        ui->SpTenDigitLabel->setText(QString::number(0));
    }
}


void SettingSpValue::on_Plus_1_Btn_clicked()
{
    int sp = ui->SpOneDigitLabel->text().toInt();
    if(sp < 9) {
        ui->SpOneDigitLabel->setText(QString::number(sp + 1));
    }
    else {
        ui->SpOneDigitLabel->setText(QString::number(0));
    }
}


void SettingSpValue::on_Plus_01_Btn_clicked()
{
    int sp = ui->SpDecimalDigitLabel->text().toInt();
    if(sp < 9) {
        ui->SpDecimalDigitLabel->setText(QString::number(sp + 1));
    }
    else {
        ui->SpDecimalDigitLabel->setText(QString::number(0));
    }
}


void SettingSpValue::on_Minus_10_Btn_clicked()
{
    int sp = ui->SpTenDigitLabel->text().toInt();
    if(sp > 0) {
        ui->SpTenDigitLabel->setText(QString::number(sp - 1));
    }
    else {
        ui->SpTenDigitLabel->setText(QString::number(9));
    }
}


void SettingSpValue::on_Minus_1_Btn_clicked()
{
    int sp = ui->SpOneDigitLabel->text().toInt();
    if(sp > 0) {
        ui->SpOneDigitLabel->setText(QString::number(sp - 1));
    }
    else {
        ui->SpOneDigitLabel->setText(QString::number(9));
    }
}


void SettingSpValue::on_Minus_01_Btn_clicked()
{
    int sp = ui->SpDecimalDigitLabel->text().toInt();
    if(sp > 0) {
        ui->SpDecimalDigitLabel->setText(QString::number(sp - 1));
    }
    else {
        ui->SpDecimalDigitLabel->setText(QString::number(9));
    }
}

