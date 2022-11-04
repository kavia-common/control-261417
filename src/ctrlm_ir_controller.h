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
#ifndef _CTRLM_IR_CONTROLLER_H_
#define _CTRLM_IR_CONTROLLER_H_

//////////////////////////////////////////
// Includes
//////////////////////////////////////////

#include <string>
#include "../ctrlm_controller.h"

//////////////////////////////////////////
// defines
//////////////////////////////////////////

#define PRODUCT_NAME_IR_DEVICE      ("IR Device")     // This needs to remain unchanged for backwards compatibility

//////////////////////////////////////////
// Enumerations
//////////////////////////////////////////



//////////////////////////////////////////
// Class ctrlm_obj_controller_ir_t
//////////////////////////////////////////

class ctrlm_obj_controller_ir_t;

class ctrlm_obj_controller_ir_t : public ctrlm_obj_controller_t {

public:
   ctrlm_obj_controller_ir_t(ctrlm_obj_network_t &network);
   ctrlm_obj_controller_ir_t();
    virtual ~ctrlm_obj_controller_ir_t();

   void print_status();

   std::string controller_type_str_get(void);

   void db_load();
   void db_store();

private:
   ctrlm_string_db_attr_t     product_name_;
};

// End Class ctrlm_obj_controller_ir_t

#endif
