/**
 * @file      app_tx.c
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

/*
 * -----------------------------------------------------------------------------
 * --- DEPENDENCIES ------------------------------------------------------------
 */

#include "app_tx.h"

#include <stddef.h>
#include <string.h>

#include "smtc_rac_api.h"
#include "smtc_hal_led.h"
#include "smtc_sw_platform_helper.h"
#include "smtc_modem_hal.h"

// Use unified logging system
#define RAC_LOG_APP_PREFIX "TX"
#include "smtc_rac_log.h"
#include "smtc_hal_dbg_trace.h"

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE MACROS-----------------------------------------------------------
 */

#define TX_PRINT( ... ) SMTC_HAL_TRACE_INFO( __VA_ARGS__ )

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE TYPES -----------------------------------------------------------
 */

typedef struct tx_s
{
    uint8_t             radio_access_id;  // store result of `smtc_rac_open_radio`
    bool                is_running;       // indicates if a TX is currently in flight
    smtc_rac_context_t* transaction;      // associated transaction
} tx_t;

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE VARIABLES -------------------------------------------------------
 */

static tx_t tx = {
    .radio_access_id = 0,  // set in `tx_init`
    .transaction     = NULL,
    .is_running      = false,
};

static uint8_t  tx_payload[PAYLOAD_SIZE] = { 0 };
static uint32_t tx_counter               = 0;

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE FUNCTIONS DECLARATION -------------------------------------------
 */

static void schedule_tx( void );
static void pre_tx_callback( void );
static void post_tx_callback( rp_status_t status );

/*
 * -----------------------------------------------------------------------------
 * --- PUBLIC FUNCTIONS DEFINITION ---------------------------------------------
 */

void tx_init( void )
{
    // Register direct radio access from RAC
    tx.radio_access_id = SMTC_SW_PLATFORM( smtc_rac_open_radio( RAC_VERY_HIGH_PRIORITY ) );
    tx.transaction     = smtc_rac_get_context( tx.radio_access_id );

    tx.transaction->scheduler_config.callback_post_radio_transaction = post_tx_callback;
    tx.transaction->scheduler_config.callback_pre_radio_transaction  = pre_tx_callback;
    tx.transaction->scheduler_config.scheduling                      = SMTC_RAC_ASAP_TRANSACTION;

    tx.transaction->modulation_type = SMTC_RAC_MODULATION_LORA;

    tx.transaction->radio_params.lora.is_tx                = true;
    tx.transaction->radio_params.lora.is_ranging_exchange  = false;
    tx.transaction->radio_params.lora.frequency_in_hz      = RF_FREQ_IN_HZ;
    tx.transaction->radio_params.lora.tx_power_in_dbm      = TX_OUTPUT_POWER_DBM;
    tx.transaction->radio_params.lora.sf                   = LORA_SPREADING_FACTOR;
    tx.transaction->radio_params.lora.bw                   = LORA_BANDWIDTH;
    tx.transaction->radio_params.lora.cr                   = LORA_CODING_RATE;
    tx.transaction->radio_params.lora.preamble_len_in_symb = LORA_PREAMBLE_LENGTH;
    tx.transaction->radio_params.lora.header_type          = LORA_PKT_LEN_MODE;
    tx.transaction->radio_params.lora.invert_iq_is_on      = LORA_IQ;
    tx.transaction->radio_params.lora.crc_is_on            = LORA_CRC;
    tx.transaction->radio_params.lora.sync_word            = ( smtc_rac_lora_syncword_t ) LORA_SYNCWORD;
    tx.transaction->radio_params.lora.tx_size              = PAYLOAD_SIZE;
    tx.transaction->radio_params.lora.max_rx_size          = 0;  // not used for TX-only

    tx.transaction->smtc_rac_data_buffer_setup.tx_payload_buffer         = tx_payload;
    tx.transaction->smtc_rac_data_buffer_setup.rx_payload_buffer         = tx_payload;
    tx.transaction->smtc_rac_data_buffer_setup.size_of_tx_payload_buffer = sizeof( tx_payload );
    tx.transaction->smtc_rac_data_buffer_setup.size_of_rx_payload_buffer = sizeof( tx_payload );

    TX_PRINT( "TX initialized - press button to send a packet\n" );
}

void tx_on_button_press( void )
{
    if( tx.is_running )
    {
        TX_PRINT( "Radio busy, ignoring press\n" );
        return;
    }

    schedule_tx( );
    tx.is_running = true;
}

/*
 * -----------------------------------------------------------------------------
 * --- PRIVATE FUNCTIONS DEFINITION --------------------------------------------
 */

static void schedule_tx( void )
{
    // Build payload: 'T' 'X' <counter> <pattern>
    memset( tx_payload, 0, sizeof( tx_payload ) );
    tx_payload[0] = 'T';
    tx_payload[1] = 'X';
    tx_payload[2] = ( uint8_t )( tx_counter & 0xFF );
    for( size_t i = 3; i < sizeof( tx_payload ); i++ )
    {
        tx_payload[i] = ( uint8_t )( 0xA0 + i );
    }

    tx.transaction->scheduler_config.start_time_ms    = smtc_modem_hal_get_time_in_ms( );
    tx.transaction->scheduler_config.duration_time_ms = 0;

    smtc_rac_return_code_t return_code =
        SMTC_SW_PLATFORM( smtc_rac_submit_radio_transaction( tx.radio_access_id ) );

    if( return_code != SMTC_RAC_SUCCESS )
    {
        TX_PRINT( "Failed to schedule TX: %d\n", ( int ) return_code );
        tx.is_running = false;
    }
    else
    {
        TX_PRINT( "TX scheduled (counter=%u, %u bytes)\n", ( unsigned ) tx_counter,
                  ( unsigned ) PAYLOAD_SIZE );
    }
}

static void pre_tx_callback( void )
{
    hal_led_set( HAL_LED_TX, true );
}

static void post_tx_callback( rp_status_t status )
{
    hal_led_set( HAL_LED_TX, false );
    tx.is_running = false;

    if( status == RP_STATUS_TX_DONE )
    {
        TX_PRINT( "TX done #%u (payload: %02X %02X %02X ...)\n", ( unsigned ) tx_counter, tx_payload[0],
                  tx_payload[1], tx_payload[2] );
        tx_counter++;
    }
    else
    {
        TX_PRINT( "TX error status=%d\n", ( int ) status );
    }
}

/* --- EOF ------------------------------------------------------------------ */
