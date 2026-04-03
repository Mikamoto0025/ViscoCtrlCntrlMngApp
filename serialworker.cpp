#include "serialworker.h"
#include <QDebug>
#include <QThread>

SerialWorker::SerialWorker(QObject *parent)
    : QObject(parent)
{
}

SerialWorker::~SerialWorker()
{
    closePort();
}

bool SerialWorker::openPort(const QString &portName,
                             qint32 baudRate,
                             QSerialPort::DataBits dataBits,
                             QSerialPort::Parity parity,
                             QSerialPort::StopBits stopBits)
{
    // qDebug() << "openPort thread:" << QThread::currentThread();

    serial = new QSerialPort(this);
    connect(serial, &QSerialPort::readyRead, this, &SerialWorker::handleReadyRead);
    connect(serial, &QSerialPort::errorOccurred, this, &SerialWorker::handleError);

    if (serial->isOpen())
        serial->close();

    serial->setPortName(portName);
    serial->setBaudRate(baudRate);
    serial->setDataBits(dataBits);
    serial->setParity(parity);
    serial->setStopBits(stopBits);
    serial->setFlowControl(QSerialPort::NoFlowControl);

    if (!serial->open(QIODevice::ReadWrite)) {
        emit errorOccurred(serial->errorString());
        return false;
    }

    qDebug() << "Opened serial port:" << portName;
    return true;
}

void SerialWorker::closePort()
{
    if (serial->isOpen())
        serial->close();
}

void SerialWorker::sendData(const QByteArray &data)
{
    if (serial->isOpen()) {
        // txQueue.enqueue(data);
        // trySendNext();
        serial->write(data);
        serial->flush();
    }
    else qDebug() << "serial not open";
}

void SerialWorker::handleReadyRead()
{
    // qDebug() << "handleReadyRead thread:" << QThread::currentThread();
    QByteArray data = serial->readAll();
    // qDebug() << "handleReadyRead" << data.toHex();
    emit receivedData(data);
}

void SerialWorker::handleError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::ResourceError) {
        emit errorOccurred(serial->errorString());
        closePort();
    }
}

void SerialWorker::trySendNext()
{
    if (state != Idle) return;
    if (txQueue.isEmpty()) return;

    QByteArray data = txQueue.dequeue();
    serial->write(data);
    serial->flush();
    state = WaitingResp;
}
