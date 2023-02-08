/*
 * If not stated otherwise in this file or this component's license file the
 * following copyright and licenses apply:
 *
 * Copyright 2015 RDK Management
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
*/
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <fcntl.h>
#include <errno.h>
#include <secure_wrapper.h>
#include "ctrlm.h"
#include "ctrlm_ipc_voice.h"
#include "ctrlm_shared_memory.h"

#define CTRLM_SHARED_MEMORY_NAME "/ctrlm_shared_memory"

#define CTRLM_VOICE_INIT_BLOB_MAX_LENGTH (16 * 1024)

typedef struct {
   char key[CTRLM_VOICE_QUERY_STRING_MAX_LENGTH];
   char value[CTRLM_VOICE_QUERY_STRING_MAX_LENGTH];
} query_string_pair_t;

typedef struct {
   uint32_t crash_count;
   uint32_t invalid_ctrlm_db;
   uint32_t invalid_hal_nvm;
   bool     sat_enabled;
   bool     mtls_enabled;
   bool     secure_url_required;
} ctrlm_shared_memory_t;

typedef struct {
   int                    fd;
   ctrlm_shared_memory_t *mmap;
} ctrlm_sm_global_t;

static ctrlm_sm_global_t g_ctrlm_sm = { -1, NULL };

bool ctrlm_sm_init() {
   bool created = false;

   if(g_ctrlm_sm.fd < 0) {
      errno = 0;
      g_ctrlm_sm.fd = shm_open(CTRLM_SHARED_MEMORY_NAME, O_CREAT | O_RDWR, 0666);

      if(g_ctrlm_sm.fd < 0) {
         int errsv = errno;
         LOG_ERROR("%s: Unable to open shared memory <%s>\n", __FUNCTION__, strerror(errsv));
         return(false);
      }
   }

   struct stat buf;
   errno = 0;
   if(fstat(g_ctrlm_sm.fd, &buf)) {
      int errsv = errno;
      LOG_ERROR("%s: Unable to stat shared memory <%s>\n", __FUNCTION__, strerror(errsv));
      ctrlm_sm_term(true);
      return(false);
   }

   if(0 == buf.st_size) {
      LOG_INFO("%s: Created shared memory region\n", __FUNCTION__);
      errno = 0;
      if(ftruncate(g_ctrlm_sm.fd, sizeof(ctrlm_shared_memory_t)) < 0) {
         int errsv = errno;
         LOG_ERROR("%s: Unable to set shared memory size %d <%s>\n", __FUNCTION__, g_ctrlm_sm.fd, strerror(errsv));
         ctrlm_sm_term(true);
         return(false);
      }
      created = true;
   }

   if(NULL == g_ctrlm_sm.mmap) {
      errno = 0;
      g_ctrlm_sm.mmap = (ctrlm_shared_memory_t *)mmap(NULL, sizeof(ctrlm_shared_memory_t), (PROT_READ | PROT_WRITE), MAP_SHARED, g_ctrlm_sm.fd, 0);

      if(NULL == g_ctrlm_sm.mmap) {
         int errsv = errno;
         LOG_ERROR("%s: unable to map shared memory %d <%s>\n", __FUNCTION__, g_ctrlm_sm.fd, strerror(errsv));
         ctrlm_sm_term(true);
         return(false);
      }

      if(created) {
         errno_t safec_rc = memset_s(g_ctrlm_sm.mmap, sizeof(ctrlm_shared_memory_t), 0, sizeof(ctrlm_shared_memory_t));
         ERR_CHK(safec_rc);
      }
   }

   LOG_INFO("%s: Shared memory open successful\n", __FUNCTION__);

   return(true);
}

void ctrlm_sm_term(bool unlink) {
   if(NULL != g_ctrlm_sm.mmap) {
      errno = 0;
      if(munmap(g_ctrlm_sm.mmap, sizeof(ctrlm_shared_memory_t)) < 0) {
         int errsv = errno;
         LOG_WARN("%s: unable to unmap shared memory %d <%s>\n", __FUNCTION__, g_ctrlm_sm.fd, strerror(errsv));
      }
      g_ctrlm_sm.mmap = NULL;
   }

   if(g_ctrlm_sm.fd > 0) {
      errno = 0;
      if(close(g_ctrlm_sm.fd) < 0) {
         int errsv = errno;
         LOG_WARN("%s: unable to close shared memory %d <%s>\n", __FUNCTION__, g_ctrlm_sm.fd, strerror(errsv));
      }
      g_ctrlm_sm.fd = -1;
   }

   if(unlink) {
      errno = 0;
      if(shm_unlink(CTRLM_SHARED_MEMORY_NAME) < 0) {
         int errsv = errno;
         LOG_ERROR("%s: unable to unlink shared memory <%s>\n", __FUNCTION__, strerror(errsv));
      }
   }
}

void ctrlm_sm_recovery_crash_count_read(uint32_t *value) {
   if(g_ctrlm_sm.mmap == NULL) {
      LOG_ERROR("%s: mmap is invalid\n", __FUNCTION__);
      return;
   }
   if(value == NULL) {
      LOG_ERROR("%s: invalid params\n", __FUNCTION__);
      return;
   }
   *value = g_ctrlm_sm.mmap->crash_count;
}

void ctrlm_sm_recovery_crash_count_write(uint32_t value) {
   if(g_ctrlm_sm.mmap == NULL) {
      LOG_ERROR("%s: mmap is invalid\n", __FUNCTION__);
      return;
   }
   g_ctrlm_sm.mmap->crash_count = value;
}

void ctrlm_sm_recovery_invalid_hal_nvm_read(uint32_t *value) {
   if(g_ctrlm_sm.mmap == NULL) {
      LOG_ERROR("%s: mmap is invalid\n", __FUNCTION__);
      return;
   }
   if(value == NULL) {
      LOG_ERROR("%s: invalid params\n", __FUNCTION__);
      return;
   }
   *value = g_ctrlm_sm.mmap->invalid_hal_nvm;
}

void ctrlm_sm_recovery_invalid_hal_nvm_write(uint32_t value) {
   if(g_ctrlm_sm.mmap == NULL) {
      LOG_ERROR("%s: mmap is invalid\n", __FUNCTION__);
      return;
   }
   g_ctrlm_sm.mmap->invalid_hal_nvm = value;
}

void ctrlm_sm_recovery_invalid_ctrlm_db_read(uint32_t *value) {
   if(g_ctrlm_sm.mmap == NULL) {
      LOG_ERROR("%s: mmap is invalid\n", __FUNCTION__);
      return;
   }
   if(value == NULL) {
      LOG_ERROR("%s: invalid params\n", __FUNCTION__);
      return;
   }
   *value = g_ctrlm_sm.mmap->invalid_ctrlm_db;
}

void ctrlm_sm_recovery_invalid_ctrlm_db_write(uint32_t value) {
   if(g_ctrlm_sm.mmap == NULL) {
      LOG_ERROR("%s: mmap is invalid\n", __FUNCTION__);
      return;
   }
   g_ctrlm_sm.mmap->invalid_ctrlm_db = value;
}

void ctrlm_sm_voice_sat_enable_read(bool &value) {
   if(g_ctrlm_sm.mmap == NULL) {
      LOG_ERROR("%s: mmap is invalid\n", __FUNCTION__);
      return;
   }
   value = g_ctrlm_sm.mmap->sat_enabled;
}

void ctrlm_sm_voice_sat_enable_write(bool value) {
   if(g_ctrlm_sm.mmap == NULL) {
      LOG_ERROR("%s: mmap is invalid\n", __FUNCTION__);
      return;
   }
   g_ctrlm_sm.mmap->sat_enabled = value;
}

void ctrlm_sm_voice_mtls_enable_read(bool &value) {
   if(g_ctrlm_sm.mmap == NULL) {
      LOG_ERROR("%s: mmap is invalid\n", __FUNCTION__);
      return;
   }
   value = g_ctrlm_sm.mmap->mtls_enabled;
}

void ctrlm_sm_voice_mtls_enable_write(bool value) {
   if(g_ctrlm_sm.mmap == NULL) {
      LOG_ERROR("%s: mmap is invalid\n", __FUNCTION__);
      return;
   }
   g_ctrlm_sm.mmap->mtls_enabled = value;
}

void ctrlm_sm_voice_secure_url_required_read(bool &value) {
   if(g_ctrlm_sm.mmap == NULL) {
      LOG_ERROR("%s: mmap is invalid\n", __FUNCTION__);
      return;
   }
   value = g_ctrlm_sm.mmap->secure_url_required;
}

void ctrlm_sm_voice_secure_url_required_write(bool value) {
   if(g_ctrlm_sm.mmap == NULL) {
      LOG_ERROR("%s: mmap is invalid\n", __FUNCTION__);
      return;
   }
   g_ctrlm_sm.mmap->secure_url_required = value;
}
