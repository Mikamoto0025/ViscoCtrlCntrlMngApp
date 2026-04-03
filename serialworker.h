#ifndef SERIALWORKER_H
#define SERIALWORKER_H

#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QQueue>
#include <QByteArray>

#define SERIAL_PORT_NAME   "COM3"
#define SERIAL_BAUD_RATE   QSerialPort::Baud38400
#define SERIAL_DATABITS    QSerialPort::Data8
#define SERIAL_PARITY      QSerialPort::EvenParity
#define SERIAL_STOPBITS    QSerialPort::TwoStop

class SerialWorker : public QObject
{
    Q_OBJECT
public:
    explicit SerialWorker(QObject *parent = nullptr);
    ~SerialWorker();

    bool openPort(const QString &portName,
                  qint32 baudRate = QSerialPort::Baud38400,
                  QSerialPort::DataBits dataBits = QSerialPort::Data8,
                  QSerialPort::Parity parity = QSerialPort::NoParity,
                  QSerialPort::StopBits stopBits = QSerialPort::OneStop);

    void closePort();

public slots:
    void sendData(const QByteArray &data);

signals:
    void receivedData(const QByteArray &data);
    void errorOccurred(const QString &error);

private slots:
    void handleReadyRead();
    void handleError(QSerialPort::SerialPortError error);
    void trySendNext();

private:
    QSerialPort *serial;
    QQueue<QByteArray> txQueue;
    QByteArray rxBuffer;

    enum State { Idle, WaitingResp };
    State state = Idle;

};

#endif // SERIALWORKER_H
