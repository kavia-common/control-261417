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

#ifndef __CTRLM_AUTH_H__
#define __CTRLM_AUTH_H__

#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <openssl/ssl.h>

#define PASSPHRASE_LEN_MAX   (32)

typedef enum {
   CTRLM_VOICE_CERT_TYPE_NONE    = 0,
   CTRLM_VOICE_CERT_TYPE_P12     = 1,
   CTRLM_VOICE_CERT_TYPE_PEM     = 2,
   CTRLM_VOICE_CERT_TYPE_X509    = 3,
   CTRLM_VOICE_CERT_TYPE_INVALID = 4
} ctrlm_voice_cert_type_t;

typedef struct {
   const char *certificate;
   const char *passphrase;
} ctrlm_voice_cert_p12_t;

typedef struct {
   const char *filename_cert;
   const char *filename_pkey;
   const char *filename_chain;
   const char *passphrase;
} ctrlm_voice_cert_pem_t;

typedef struct {
   X509 *          cert_x509;
   EVP_PKEY *      cert_pkey;
   STACK_OF(X509) *cert_chain;
} ctrlm_voice_cert_x509_t;

typedef struct {
   ctrlm_voice_cert_type_t type;
   union {
   ctrlm_voice_cert_p12_t  p12;
   ctrlm_voice_cert_pem_t  pem;
   ctrlm_voice_cert_x509_t x509;
   } cert;
} ctrlm_voice_cert_t;

class ctrlm_auth_t {
public:
   ctrlm_auth_t();
   virtual ~ctrlm_auth_t();

   virtual bool is_ready()                                    = 0;
   virtual bool get_receiver_id(std::string &receiver_id)     = 0;
   virtual bool get_device_id(std::string &device_id)         = 0;
   virtual bool get_account_id(std::string &account_id)       = 0;
   virtual bool get_partner_id(std::string &partner_id)       = 0;
   virtual bool get_experience(std::string &experience)       = 0;
   virtual bool get_sat(std::string &sat, time_t &expiration) = 0;
   virtual bool supports_sat_expiration() const               = 0;
   virtual bool device_cert_get(ctrlm_voice_cert_t &device_cert, bool &ocsp_verify);

private:
   virtual bool device_cert_passphrase_get(void);
   virtual bool device_cert_p12_set(const char *certificate);

   ctrlm_voice_cert_t device_cert;
   bool               ocsp_verify;
   char               cert_p12_passphrase[PASSPHRASE_LEN_MAX + 1];

};

ctrlm_auth_t *ctrlm_auth_service_create(std::string url);

#endif
