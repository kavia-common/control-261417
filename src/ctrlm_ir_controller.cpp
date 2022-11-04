/*
 * If not stated otherwise in this file or this component's license file the
 * following copyright and licenses apply:
 *
 * Copyright 2014 RDK Management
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
// Defines

// Includes

#include "ctrlm.h"
#include "ctrlm_ir_controller.h"
#include "ctrlm_utils.h"
#include "ctrlm_database.h"

using namespace std;


ctrlm_obj_controller_ir_t::ctrlm_obj_controller_ir_t(ctrlm_obj_network_t &network) :
   ctrlm_obj_controller_t(CTRLM_MAIN_CONTROLLER_ID_IR, network, 0),
   product_name_("Product Name", PRODUCT_NAME_IR_DEVICE, &network, CTRLM_MAIN_CONTROLLER_ID_IR, "controller_name")      // This needs to remain unchanged for backwards compatibility with BLE
{
   last_key_time_.set_key("last_key_time");     // This needs to remain unchanged for backwards compatibility with BLE
}

ctrlm_obj_controller_ir_t::ctrlm_obj_controller_ir_t() {
   LOG_INFO("%s: default constructor\n", __FUNCTION__);
}

ctrlm_obj_controller_ir_t::~ctrlm_obj_controller_ir_t() {
   LOG_INFO("ctrlm_obj_controller_ir_t destructor\n");
}

std::string ctrlm_obj_controller_ir_t::controller_type_str_get(void) {
   return "INFRARED_CONTROLLER";
}

void ctrlm_obj_controller_ir_t::db_load() {
   ctrlm_db_attr_read(&product_name_);
   ctrlm_db_attr_read(&last_key_time_);
   ctrlm_db_attr_read(&last_key_code_);
}

void ctrlm_obj_controller_ir_t::db_store() {
   ctrlm_db_attr_write(&product_name_);
   ctrlm_db_attr_write(&last_key_time_);
   ctrlm_db_attr_write(&last_key_code_);
}

void ctrlm_obj_controller_ir_t::print_status() {
   char time_last_key_str[CTRLM_MAX_TIME_STR_LEN];
   errno_t safec_rc = -1;

   // Format time strings
   if(this->last_key_time_get() == 0) {
      safec_rc = strcpy_s(time_last_key_str, sizeof(time_last_key_str), "NEVER");
      ERR_CHK(safec_rc);
   } else {
      time_last_key_str[0] = '\0';
      time_t last_key_time = this->last_key_time_get();
      strftime(time_last_key_str, CTRLM_MAX_TIME_STR_LEN, "%F %T", localtime((time_t *)&last_key_time));
   }

   LOG_WARN("------------------------------------------------------------\n");
   LOG_INFO("%s: Controller ID                : %s\n", __FUNCTION__, controller_type_str_get().c_str());
   LOG_INFO("%s:\n", __FUNCTION__);
   LOG_INFO("%s: Last Key Code                : %u (%s key)\n", __FUNCTION__, this->last_key_code_get(), ctrlm_ble_key_code_str(this->last_key_code_get(), false));
   LOG_INFO("%s: Last Key Time                : %s\n", __FUNCTION__, time_last_key_str);
   LOG_WARN("------------------------------------------------------------\n");
}