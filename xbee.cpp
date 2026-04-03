#include "xbee.h"
#include <QDebug>

XBee::XBee(QObject *parent) : QObject(parent) {}

void XBee::parseData(const QByteArray &data)
{
    buffer += data;
    parseBuffer();
}

void XBee::parseBuffer()
{
    // qDebug() << "parseBuffer" << buffer.toHex();
    while(buffer.size() >= 3){
        if((quint8)buffer.at(0) != 0x7E){
            buffer.remove(0,1);
            continue;
        }

        int length = ((quint8)buffer.at(1)<<8) | (quint8)buffer.at(2);

        if(buffer.size() < length + 4) {
            // qDebug() << "parseBuffer length" << length << buffer.size();
            return; // フルフレームが揃うまで待機
        }

        QByteArray frame = buffer.mid(3, length);
        quint8 checksum = buffer.at(3 + length);
        buffer.remove(0, length + 4);

        quint8 sum = 0;
        for(const auto &b : frame) sum += (quint8)b;
        sum += checksum;
        if(sum != 0xFF){
            qWarning() << "Checksum error, discard frame";
            continue;
        }

        // qDebug() << "parseBuffer frame" << frame.toHex();
        if((quint8)frame.at(0) == API_FRMTYP_RCVPKT){ // Receive Packet
            QByteArray rfData = frame.mid(12); // RF Data
            emit rfDataReceived(rfData); // メインスレッドへ
        }
        if((quint8)frame.at(0) == API_FRMTYP_EXTXSTS) {
            // qDebug() << "XBee API_FRMTYP_EXTXSTS"
            //          << QString::number((quint8)frame.at(0), 16)
            //          << QString::number((quint8)frame.at(1), 16)
            //          << QString::number((quint8)frame.at(2), 16)
            //          << QString::number((quint8)frame.at(3), 16)
            //          << QString::number((quint8)frame.at(4), 16)
            //          << QString::number((quint8)frame.at(5), 16)
            //          << QString::number((quint8)frame.at(6), 16)
            //          << QString::number((quint8)frame.at(7), 16);
            if((quint8)frame.at(5) != 0) emit PingNgSignal();
        }
    }
}

/************************************************************************
* Function Name: XbeeCalcChecksum
* Description  : チェックサム算出.
* Arguments    : frame_data - フレームデータの格納先
*                size - フレームデータのサイズ
* Return Value : ChkSumVal -
*                   0xFF ‐  (Frame dataの合計 & 0xFF)
*************************************************************************/
unsigned char XBee::Xbee_CalcChecksum(const unsigned char *frame_data, int size)
{
    unsigned char i;           //ループカウンタ
    unsigned char ChkSumSiz;   //チェックサム対象データサイズ
    unsigned char ChkSumVal;   //チェックサム値

    ChkSumSiz = size - 4;      //チェックサム対象のサイズ算出（全体からStart Delimiter, Length, Checksumのサイズを除く）
    ChkSumVal = 0;
    frame_data = frame_data + 3;   //4バイト目（フレームタイプ）から算出開始
    for (i = 0 ; i < ChkSumSiz ; i++) {
        ChkSumVal = ChkSumVal + *frame_data;
        frame_data++;
    }
    ChkSumVal = 0xff - (ChkSumVal & 0xff);
    return ChkSumVal;          // 計算したチェックサム値を返す
}

/************************************************************************
* Function Name: XbeeCalcChecksum
* Description  : チェックサム算出.
* Arguments    : frame_data - フレームデータの格納先
*                size - フレームデータのサイズ
* Return Value : 0 ＝ 正常　 0以外なら異常
*************************************************************************/
char XBee::Xbee_CheckSum_Scan(const unsigned char *frame_data, int size)
{
    return Xbee_CalcChecksum(frame_data, size) - frame_data[size - 1];
}

/************************************************************************
* Function Name: Xbee_MakeFrameTrnsRq
* Description  : Transmit Requestフレーム作成
* Arguments    : frame_data - 作成するTransmit Requestフレームの格納先
*                adrs - 送信先アドレス
*                data - ペイロードデータの格納先
*                num - ペイロードデータサイズ
* Return Value : FrameSize - 作成したTransmit Requestフレームサイズ
*************************************************************************/
int XBee::Xbee_MakeFrameTrnsRq(unsigned char *packet_dt, unsigned long long adrs, const unsigned char *data, int num)
{
    int FrmSize, ChkSize, i;

    packet_dt[0] = API_START_DELIMTER;            // 開始コード
    FrmSize = num + TRNSRQ_FRAMESIZE_NONDAT;      // フレームデータの長さ（ペイロードサイズ + ペイロード以外の固定サイズ）
    packet_dt[1] = FrmSize / 0x100;               // 上位バイト
    packet_dt[2] = FrmSize % 0x100;               // 下位バイト
    packet_dt[3] = API_FRMTYP_TRNSRQ;             // フレームタイプ
    packet_dt[4] = API_FRAMEID_NOTZERO;           // フレームID
    packet_dt[5] = adrs / 0x100000000000000;      // 送信先の64ビットアドレス
    packet_dt[6] = adrs / 0x1000000000000;        // 送信先の64ビットアドレス
    packet_dt[7] = adrs / 0x10000000000;          // 送信先の64ビットアドレス
    packet_dt[8] = adrs / 0x100000000;            // 送信先の64ビットアドレス
    packet_dt[9] = adrs / 0x1000000;              // 送信先の64ビットアドレス
    packet_dt[10] = adrs / 0x10000;               // 送信先の64ビットアドレス
    packet_dt[11] = adrs / 0x100;                 // 送信先の64ビットアドレス
    packet_dt[12] = adrs % 0x100;                 // 送信先の64ビットアドレス
    packet_dt[13] = 0xFF;                         // 送信先の16ビットアドレス
    packet_dt[14] = 0xFE;
    packet_dt[15] = 0x00;                         // 最大ホップ数
    packet_dt[16] = 0x00;                         // 送信オプション
    for (i = 0 ; i < num ; i++) {
        packet_dt[17 + i] = *data;                // 送信するユーザーデータ
        data++;
    }
    i = 17 + num;
    ChkSize = i + 1;                              //チェックサム含めたフレーム全体のサイズ
    packet_dt[i] =Xbee_CalcChecksum(packet_dt, ChkSize);    // チェックサム算出

    return ChkSize;                               // 作成したパケットの長さを返す
}

/************************************************************************
* Function Name: Xbee_MakeFrameTrnsRq
* Description  : Transmit Requestフレーム作成
* Arguments    : frame_data - 作成するTransmit Requestフレームの格納先
*                adrs - 送信先アドレス
*                data - ペイロードデータの格納先
*                num - ペイロードデータサイズ
* Return Value : FrameSize - 作成したTransmit Requestフレームサイズ
*************************************************************************/
int XBee::Xbee_AnalysisFrame(const unsigned char *frame_data, int frm_size, unsigned char *rcv_data, int rcv_size)
{
    int ChkSize, i;

    //開始コードチェック
    if(API_START_DELIMTER != frame_data[0]) return -1;     //フレームの先頭が開始コード以外は異常のため、データを破棄する
    //チェックサム照合
    ChkSize = Xbee_CheckSum_Scan(frame_data, frm_size);
    if(0 != ChkSize) return -2;   //チェックサムエラーの場合はデータ異常になっているため、破棄する
    //フレームタイプチェック
    if(API_FRMTYP_RCVPKT != frame_data[3]) return -3;      //フレームタイプがReceive Packet以外は受け付けない

    //正常にReceive Packetを受信
    for (i = 0 ; i < rcv_size ; i++) {
        rcv_data[i] =  frame_data[15 + i];
    }
    return 0;
}
