#pragma once

#include <cstdint>
#include <string.h>

// CRC16校验工具类
class CRCUtil {
public:
    // 计算CRC16校验值（Modbus协议常用多项式0x8005）
    static uint16_t calculateCRC16(const unsigned char* data, uint32_t length) {
        uint16_t crc = 0xFFFF;  // 初始值 
        for (uint32_t i = 0; i < length; i++) {
            crc ^= (uint16_t)data[i];  // 异或输入字节
            for (int j = 0; j < 8; j++) {
                if (crc & 0x0001) {    // 最低位为1
                    crc >>= 1;
                    crc ^= 0xA001;     // 多项式反转0x8005 -> 0xA001
                }
                else {
                    crc >>= 1;
                }
            }
        }
        return crc;
    }


    // 将CRC16值转换为char数组（大端模式）
    static void crc16ToBytes(uint16_t crc, char* outBuffer) {
        outBuffer[0] = (crc >> 8) & 0xFF;  // 高8位
        outBuffer[1] = crc & 0xFF;         // 低8位
    }


    // 从char数组解析CRC16值（大端模式）
    static uint16_t bytesToCrc16(const char* inBuffer) {
        return (uint16_t)((inBuffer[0] << 8) | (inBuffer[1] & 0xFF));
    }
};

// 