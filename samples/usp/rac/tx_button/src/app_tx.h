/**
 * @file      app_tx.h
 *
 * @brief     LoRa TX-only example (button triggered) for LR20xx chip - Zephyr port
 *
 * The Clear BSD License
 * Copyright Semtech Corporation 2025. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the disclaimer
 * below) provided that the following conditions are met:
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the distribution.
 *     * Neither the name of the Semtech corporation nor the
 *       names of its contributors may be used to endorse or promote products
 *       derived from this software without specific prior written permission.
 *
 * NO EXPRESS OR IMPLIED LICENSES TO ANY PARTY'S PATENT RIGHTS ARE GRANTED BY
 * THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
 * CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT
 * NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL SEMTECH CORPORATION BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef APP_TX_H
#define APP_TX_H

/*
 * -----------------------------------------------------------------------------
 * --- PUBLIC MACROS -----------------------------------------------------------
 */

/* NOTE: these parameters must MATCH the receiver's settings (freq/SF/BW/CR/IQ/syncword/CRC).
 * Defaults below mirror the CAD sample so a device running cad (CAD_RX) can receive this TX.
 */

#ifndef RF_FREQ_IN_HZ
#define RF_FREQ_IN_HZ 868100000
#endif  // RF_FREQ_IN_HZ

#ifndef LORA_SYNCWORD
#define LORA_SYNCWORD 0x34  // 0x34 = public (LoRaWAN); 0x12 = private P2P
#endif  // LORA_SYNCWORD

#ifndef LORA_SPREADING_FACTOR
#define LORA_SPREADING_FACTOR RAL_LORA_SF7
#endif  // LORA_SPREADING_FACTOR

#ifndef LORA_BANDWIDTH
#define LORA_BANDWIDTH RAL_LORA_BW_125_KHZ
#endif  // LORA_BANDWIDTH

#ifndef LORA_CODING_RATE
#define LORA_CODING_RATE RAL_LORA_CR_4_5
#endif  // LORA_CODING_RATE

#ifndef LORA_IQ
#define LORA_IQ true
#endif  // LORA_IQ

#ifndef TX_OUTPUT_POWER_DBM
#define TX_OUTPUT_POWER_DBM 14
#endif  // TX_OUTPUT_POWER_DBM

#ifndef PAYLOAD_SIZE
#define PAYLOAD_SIZE 8
#endif  // PAYLOAD_SIZE

#ifndef LORA_PREAMBLE_LENGTH
#define LORA_PREAMBLE_LENGTH 2000  // ≈2.05s @ SF7/BW125 — dài hơn CAD_DELAY_MS (1000ms) để CAD luôn bắt được
#endif  // LORA_PREAMBLE_LENGTH

#ifndef LORA_CRC
#define LORA_CRC false
#endif  // LORA_CRC

#ifndef LORA_PKT_LEN_MODE
#define LORA_PKT_LEN_MODE RAL_LORA_PKT_EXPLICIT
#endif  // LORA_PKT_LEN_MODE

/*
 * -----------------------------------------------------------------------------
 * --- PUBLIC FUNCTIONS PROTOTYPES ---------------------------------------------
 */

/**
 * @brief Initialize TX example (register direct radio access in RAC)
 */
void tx_init( void );

/**
 * @brief Send one LoRa packet on button press
 */
void tx_on_button_press( void );

#endif  // APP_TX_H
