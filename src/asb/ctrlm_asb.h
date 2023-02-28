/*
* ============================================================================
* RDK MANAGEMENT, LLC CONFIDENTIAL AND PROPRIETARY
* ============================================================================
* This file (and its contents) are the intellectual property of RDK Management, LLC.
* It may not be used, copied, distributed or otherwise  disclosed in whole or in
* part without the express written permission of RDK Management, LLC.
* ============================================================================
* Copyright (c) 2015 RDK Management, LLC. All rights reserved.
* ============================================================================
*/

#ifndef __CTRLM_ASB_H__
#define __CTRLM_ASB_H__

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

/**
 * @brief The current asb key derivation methods are stored in 1 byte bitmask as defined in XRC spec
 */
typedef uint8_t asb_key_derivation_bitmask_t;

/**
 * @brief The key derivation method is one bit in a key derivation bitmask
 */
typedef uint8_t asb_key_derivation_method_t;

/* -- API Function Declarations -- */
/**
 * @brief The ASB Library init function.
 *
 * This function MUST be called before calling any other ASB Library Function. The function takes care
 * of retrieving the secrets from the firmware.
 *
 * @return 0 on success, 1 on error.
 */
int                          asb_init();
/**
 * @brief The ASB Library GET API for supported key derivation methods.
 *
 * This function gets the supported key derivation bitmask.
 *
 * @return The bitmask of supported key derivation methods.
 */
asb_key_derivation_bitmask_t asb_key_derivation_methods_get();
/**
 * @brief The ASB Library API for key derivation.
 *
 * This function derives a new key in the output buffer using the requested key derivation method.
 *
 * @return 0 on success, 1 on error.
 */
int                          asb_key_derivation(uint8_t *input, uint8_t *output, asb_key_derivation_method_t method);
/**
 * @brief The ASB Library API destroy.
 *
 * This function writes over the secrets with null data and then cleans up resources.
 *
 */
void                         asb_destroy();

/* -- Defines -- */
#define ASB_VERSION             "1.3"        ///< Version of this ASB Library
#define AES_KEY_LEN             (16)         ///< AES Key Length
#define ASB_KEY_DERIVATION_NONE (0b00000000) ///< Key Derivation Method None bit
#define ASB_KEY_DERIVATION_1    (0b10000000) ///< Key Derivation Method 1 bit

#endif
