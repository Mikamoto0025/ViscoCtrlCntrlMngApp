#ifndef XBEE_H
#define XBEE_H

#include <QObject>
#include <QByteArray>

/* 定数 */
//開始コード
#define API_START_DELIMTER  0x7E        //Start Delimiter
//フレームタイプ
#define API_FRMTYP_64TRNSRQ 0x00        //64-bit Transmit Request
#define API_FRMTYP_16TRNSRQ 0x01        //16-bit Transmit Request
#define API_FRMTYP_AT       0x08        //Local AT Command Request
#define API_FRMTYP_ATQUE    0x09        //Local Queue AT Command Request
#define API_FRMTYP_TRNSRQ   0x10        //Transmit Request
#define API_FRMTYP_EXADRS   0x11        //Explicit Addressing Command Request
#define API_FRMTYP_RMTATRQ  0x17        //Remote AT Command Request
#define API_FRMTYP_BLEULRQ  0x2C        //BLE Unlock Request
#define API_FRMTYP_UDRLYINP 0x2D        //User Data Relay Input
#define API_FRMTYP_SCRSSCTL 0x2E        //Secure Session Control
#define API_FRMTYP_64RCVPKT 0x80        //64-bit Receive Packet
#define API_FRMTYP_16RCVPKT 0x81        //16-bit Receive Packet
#define API_FRMTYP_64IOSPID 0x82        //64-bit I/O Sample Indicator
#define API_FRMTYP_16IOSPID 0x83        //16-bit I/O Sample Indicator
#define API_FRMTYP_ATRES    0x88        //Local AT Command Response
#define API_FRMTYP_TRNSSTS  0x89        //Transmit Status
#define API_FRMTYP_MDMSTS   0x8A        //Modem Status
#define API_FRMTYP_EXTXSTS  0x8B        //Extended Transmit Status
#define API_FRMTYP_RCVPKT   0x90        //Receive Packet (AO=0)
#define API_FRMTYP_EXRCVIND 0x91        //Explicit Rx Indicator (AO=1)
#define API_FRMTYP_IOSPIND  0x92        //IO Sample Indicator
#define API_FRMTYP_RMTATRES 0x97        //Remote Command Response
#define API_FRMTYP_EXMDMSTS 0x98        //Extended Modem Status
#define API_FRMTYP_BLEULRS  0xAC        //BLE Unlock Response
#define API_FRMTYP_UDRLYOTP 0xAD        //User Data Relay Output
#define API_FRMTYP_SCRSSRES 0xAE        //Secure Session Response
//フレームID
#define API_FRAMEID_ZERO    0x00        //set to zero value to disable the tx-status response
#define API_FRAMEID_NOTZERO 0x01        //set to a non-zero value to enable the tx-status response
//16bit送信先アドレス
#define API_16DSTADR_COORD  0x0000      //Coordinator address
#define API_16DSTADR_UNKWN  0xFFFE      //Unknown address if the destination's 16-bit address is unknown, or if sending a broadcast(64-bit address)
//64bit送信先アドレス
#define API_64DSTADR_COORD  0x0000000000000000      //Coordinator's address
#define API_64DSTADR_BDCAST 0x000000000000FFFF      //Broadcast address
#define API_64DSTADR_UNKWN  0xFFFFFFFFFFFFFFFF      //Unknown address if the destination's 64-bit address is unknown or if sending a broadcast(16-bit address)

//オプション
#define API_TRNS_OPT        0x01        //set to a non-zero value to enable the tx-status response

/* フレーム構造体 */
//Transmit Request
#define TRNSRQ_FRAMESIZE_NONDAT     14  //フレームデータのペイロードデータ以外の固定サイズ
typedef struct {
    unsigned char ucStartDelmiter;      //開始コード
    unsigned char ucLengthMsb;          //フレームデータ長MSB
    unsigned char ucLengthLsb;          //フレームデータ長LSB
    unsigned char ucFrameType;          //フレームタイプ
    unsigned char ucFrameId;            //フレームID
    unsigned char ucDestAdrs64[8];      //64bit送信先アドレス
    unsigned char ucDestAdrs16[2];      //16bit送信先アドレス
    unsigned char ucBcRadius;           //ブロードキャスト半径
    unsigned char ucOptions;            //送信オプション
    unsigned char* pPayloadData;        //ペイロードデータ
    unsigned char ucChecksum;           //チェックサム
} ST_API_FRAME_TR;

//Receive Packet
typedef struct {
    unsigned char ucStartDelmiter;      //開始コード
    unsigned char ucLengthMsb;          //フレームデータ長MSB
    unsigned char ucLengthLsb;          //フレームデータ長LSB
    unsigned char ucFrameType;          //フレームタイプ
    unsigned char ucSrcAdrs64[8];       //64bit送信元アドレス
    unsigned char ucSrcAdrs16[2];       //16bit送信元アドレス
    unsigned char ucOptions;            //受信オプション
    unsigned char* pRcvData;            //受信データ
    unsigned char ucChecksum;           //チェックサム
} ST_API_FRAME_RCVPKT;

class XBee : public QObject
{
    Q_OBJECT
public:
    explicit XBee(QObject *parent = nullptr);
    static unsigned char Xbee_CalcChecksum(const unsigned char *frame_data, int size);
    static char Xbee_CheckSum_Scan(const unsigned char *frame_data, int size);
    static int Xbee_MakeFrameTrnsRq(unsigned char *packet_dt, unsigned long long adrs, const unsigned char *data, int num);
    static int Xbee_AnalysisFrame(const unsigned char *frame_data, int frm_size, unsigned char *rcv_data, int rcv_size);

public slots:
    void parseData(const QByteArray &data); // SerialWorkerから断片データを受け取る

signals:
    void rfDataReceived(const QByteArray &rfData); // メインスレッドへ通知
    void PingNgSignal();

private:
    QByteArray buffer; // 受信バッファ
    void parseBuffer(); // バッファ解析
};

#endif // XBEE_H
