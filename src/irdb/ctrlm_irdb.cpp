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

#include "ctrlm_irdb.h"
#include "ctrlm_network.h"
#include <algorithm>
#include "ctrlm_log.h"
#include "ctrlm_utils.h"
#if defined(PLATFORM_STB) && defined(CTRLM_THUNDER)
#include "ctrlm_thunder_controller.h"
#endif


ctrlm_irdb_ir_code_set_t::ctrlm_irdb_ir_code_set_t(ctrlm_irdb_dev_type_t type, ctrlm_irdb_ir_entry_id_t id) {
   type_ = type;
   id_   = id;
}

void ctrlm_irdb_ir_code_set_t::add_key(ctrlm_key_code_t key, ctrlm_irdb_ir_code_t ir_code) {
   ir_codes_[key] = ir_code;
}

std::map<ctrlm_key_code_t, ctrlm_irdb_ir_code_t> *ctrlm_irdb_ir_code_set_t::get_key_map() {
   return &ir_codes_;
}

ctrlm_irdb_dev_type_t ctrlm_irdb_ir_code_set_t::get_type() {
   return type_;
}

ctrlm_irdb_ir_entry_id_t ctrlm_irdb_ir_code_set_t::get_id() {
   return id_;
}

#if defined(PLATFORM_STB) && defined(CTRLM_THUNDER)
static int _on_thunder_ready_thread(void *data) {
    ctrlm_irdb_t *irdb = (ctrlm_irdb_t *)data;
    if(irdb) {
        irdb->on_thunder_ready();
    } else {
        LOG_ERROR("%s: irdb is null\n", __FUNCTION__);
    }
    return(0);
} 

static void _on_thunder_ready(void *data) {
    g_idle_add(_on_thunder_ready_thread, data);
}
#endif

ctrlm_irdb_t::ctrlm_irdb_t(ctrlm_irdb_mode_t mode) {
    this->mode        = mode;
    this->ipc         = NULL;
    this->initialized = 0;
#if defined(PLATFORM_STB) && defined(CTRLM_THUNDER)
    Thunder::Controller::ctrlm_thunder_controller_t *controller = Thunder::Controller::ctrlm_thunder_controller_t::getInstance();
    if(controller) {
        if(controller->is_ready()) {
            this->on_thunder_ready();
        } else {
            controller->add_ready_handler(_on_thunder_ready, (void *)this);
        }
    } else {
        LOG_ERROR("%s: Thunder controller is NULL\n", __FUNCTION__);
    }
#endif
    #if defined(IRDB_HDMI_DISCOVERY)
    LOG_INFO("%s: HDMI Support Enabled\n", __FUNCTION__);
    #endif
    #if defined(IRDB_CEC_DISCOVERY)
    LOG_INFO("%s: CEC Support Enabled\n", __FUNCTION__);
    #endif
}

ctrlm_irdb_t::~ctrlm_irdb_t() {
    if(this->ipc) {
        this->ipc->deregister_ipc();
        delete this->ipc;
        this->ipc = NULL;
    }
}

bool comp_autolookup_ranked_list (ctrlm_irdb_autolookup_entry_ranked_t i,ctrlm_irdb_autolookup_entry_ranked_t j) { 
    // Sort descending order
    return (i.rank > j.rank);
}

ctrlm_irdb_autolookup_ranked_list_by_type_t ctrlm_irdb_t::get_ir_codes_by_autolookup() {
    ctrlm_irdb_autolookup_ranked_list_by_type_t ret;
    LOG_INFO("%s: \n", __FUNCTION__);

#if defined(PLATFORM_STB) && defined(CTRLM_THUNDER)
#if defined(IRDB_HDMI_DISCOVERY)
    // Check EDID data
    std::vector<uint8_t> edid;
    this->display_settings.get_edid(edid);
    if(edid.size() > 0) {
        ctrlm_irdb_dev_type_t type = CTRLM_IRDB_DEV_TYPE_INVALID;
        auto ir_codes = this->get_ir_codes_by_edid(type, edid.data(), edid.size());
        if(type != CTRLM_IRDB_DEV_TYPE_INVALID) {
            if(ir_codes.size() > 0) {
                ret[type].insert(ret[type].end(), ir_codes.begin(), ir_codes.end());
            } else {
                LOG_WARN("%s: no codes for edid data\n", __FUNCTION__);
            }
        } else {
            LOG_ERROR("%s: edid dev type invalid\n", __FUNCTION__);
        }
    } else {
        LOG_INFO("%s: No EDID data\n", __FUNCTION__);
    }
#endif
#if defined(IRDB_CEC_DISCOVERY)
    // Check CEC data
    std::vector<Thunder::CEC::cec_device_t> cec_devices;
    this->cec.get_cec_devices(cec_devices);
    if(cec_devices.size() > 0) {
        for(auto &itr : cec_devices) {
            ctrlm_irdb_dev_type_t type = CTRLM_IRDB_DEV_TYPE_INVALID;
            auto ir_codes = this->get_ir_codes_by_cec(type, itr.osd, (unsigned int)itr.vendor_id, itr.logical_address);
            if(type != CTRLM_IRDB_DEV_TYPE_INVALID) {
                if(ir_codes.size() > 0) {
                    ret[type].insert(ret[type].end(), ir_codes.begin(), ir_codes.end());
                } else {
                    LOG_WARN("%s: no code for cec device <%s>\n", __FUNCTION__, itr.osd.c_str());
                }
            } else {
                LOG_WARN("%s: cec dev type invalid\n", __FUNCTION__);
            }
        }
    } else {
        LOG_INFO("%s: No CEC device data\n", __FUNCTION__);
    }
#endif
#elif defined(PLATFORM_TV) && defined(CTRLM_THUNDER)
#if defined(IRDB_HDMI_DISCOVERY)
    // Check Infoframe data
    std::map<int, std::vector<uint8_t> > infoframes;
    this->hdmi_input.get_infoframes(infoframes);
    for(auto &itr : infoframes) {
        if(itr.second.size() > 0) {
            ctrlm_irdb_dev_type_t type = CTRLM_IRDB_DEV_TYPE_INVALID;
            auto ir_codes = this->get_ir_codes_by_infoframe(type, itr.second.data(), itr.second.size());
            if(type != CTRLM_IRDB_DEV_TYPE_INVALID) {
                if(ir_codes.size() > 0) {
                    ret[type].insert(ret[type].end(), ir_codes.begin(), ir_codes.end());
                } else {
                    LOG_WARN("%s: no code for port %d infoframe\n", __FUNCTION__, itr.first);
                }
            } else {
                LOG_WARN("%s: port %d infoframe dev type invalid\n", __FUNCTION__, itr.first);
            }
        } else {
            LOG_INFO("%s: no infoframe for port %d\n", __FUNCTION__, itr.first);
        }
    }
#endif
#if defined(IRDB_CEC_DISCOVERY)
    // Check CEC data
    std::vector<Thunder::CEC::cec_device_t> cec_devices;
    this->cec_sink.get_cec_devices(cec_devices);
    if(cec_devices.size() > 0) {
        for(auto &itr : cec_devices) {
            ctrlm_irdb_dev_type_t type = CTRLM_IRDB_DEV_TYPE_INVALID;
            auto ir_codes = this->get_ir_codes_by_cec(type, itr.osd, (unsigned int)itr.vendor_id, itr.logical_address);
            if(type != CTRLM_IRDB_DEV_TYPE_INVALID) {
                if(ir_codes.size() > 0) {
                    ret[type].insert(ret[type].end(), ir_codes.begin(), ir_codes.end());
                } else {
                    LOG_WARN("%s: no code for cec device <%s>\n", __FUNCTION__, itr.osd.c_str());
                }
            } else {
                LOG_WARN("%s: cec dev type invalid\n", __FUNCTION__);
            }
        }
    } else {
        LOG_INFO("%s: No CEC device data\n", __FUNCTION__);
    }
#endif
#endif

    // Sort the code lists by the rank value in descending order so that the best codes are listed first in the lists.
    if(ret.count(CTRLM_IRDB_DEV_TYPE_TV) > 0) {
        // sort, but keep the original order of items that have the same rank
        std::stable_sort(ret[CTRLM_IRDB_DEV_TYPE_TV].begin(), ret[CTRLM_IRDB_DEV_TYPE_TV].end(), comp_autolookup_ranked_list);
        // delete duplicate entries
        ret[CTRLM_IRDB_DEV_TYPE_TV].erase( unique( ret[CTRLM_IRDB_DEV_TYPE_TV].begin(), ret[CTRLM_IRDB_DEV_TYPE_TV].end() ), ret[CTRLM_IRDB_DEV_TYPE_TV].end() );
    }
    if(ret.count(CTRLM_IRDB_DEV_TYPE_AVR) > 0) {
        // sort, but keep the original order of items that have the same rank
        std::stable_sort(ret[CTRLM_IRDB_DEV_TYPE_AVR].begin(), ret[CTRLM_IRDB_DEV_TYPE_AVR].end(), comp_autolookup_ranked_list);
        // delete duplicate entries
        ret[CTRLM_IRDB_DEV_TYPE_AVR].erase( unique( ret[CTRLM_IRDB_DEV_TYPE_AVR].begin(), ret[CTRLM_IRDB_DEV_TYPE_AVR].end() ), ret[CTRLM_IRDB_DEV_TYPE_AVR].end() );
    }

    return(ret);
}

bool ctrlm_irdb_t::can_get_ir_codes_by_autolookup() { 
    return(false);
}

bool ctrlm_irdb_t::initialize_irdb() { 
    return(this->initialized > 0);
}

bool ctrlm_irdb_t::get_initialized() {
    return(this->initialized > 0);
}

#if defined(CTRLM_THUNDER)
void ctrlm_irdb_t::on_thunder_ready() {
    #if defined(PLATFORM_STB) && defined(IRDB_CEC_DISCOVERY)
    if(!this->cec.is_activated()) {
        LOG_INFO("%s: CEC Thunder Plugin not activated.. Activating..\n", __FUNCTION__);
        if(this->cec.activate()) {
            if(this->cec.enable(true)) {
                LOG_INFO("%s: CEC enabled\n", __FUNCTION__);
            } else {
                LOG_WARN("%s: CEC failed to enable\n", __FUNCTION__);
            }
        } else {
            XLOGD_TELEMETRY("%s: failed to activate CEC Plugin\n", __FUNCTION__);
        }
    }
    #endif
}
#endif

bool ctrlm_irdb_t::_set_ir_codes(ctrlm_network_id_t network_id, ctrlm_controller_id_t controller_id, ctrlm_irdb_ir_code_set_t &ir_codes, ctrlm_irdb_vendor_t vendor) {
    bool ret = false;
    sem_t semaphore;

    LOG_INFO("%s: Setting IR codes for (%u, %u)\n", __FUNCTION__, network_id, controller_id);

    ctrlm_main_queue_msg_ir_set_code_t msg = {0};

    sem_init(&semaphore, 0, 0);

    msg.network_id         = network_id;
    msg.controller_id      = controller_id;
    msg.ir_codes           = &ir_codes;
    msg.success            = &ret;
    msg.semaphore          = &semaphore;
    msg.vendor             = vendor;

    ctrlm_main_queue_handler_push(CTRLM_HANDLER_NETWORK, (ctrlm_msg_handler_network_t)&ctrlm_obj_network_t::req_process_ir_set_code, &msg, sizeof(msg), NULL, network_id);

    sem_wait(&semaphore);
    sem_destroy(&semaphore);

    return(ret);
}

bool ctrlm_irdb_t::_clear_ir_codes(ctrlm_network_id_t network_id, ctrlm_controller_id_t controller_id) {
    bool ret = false;
    sem_t semaphore;

    LOG_INFO("%s: Clearing IR codes for (%u, %u)\n", __FUNCTION__, network_id, controller_id);

    ctrlm_main_queue_msg_ir_clear_t msg = {0};

    sem_init(&semaphore, 0, 0);

    msg.network_id    = network_id;
    msg.controller_id = controller_id;
    msg.success       = &ret;
    msg.semaphore     = &semaphore;

    ctrlm_main_queue_handler_push(CTRLM_HANDLER_NETWORK, (ctrlm_msg_handler_network_t)&ctrlm_obj_network_t::req_process_ir_clear_codes, &msg, sizeof(msg), NULL, network_id);

    sem_wait(&semaphore);
    sem_destroy(&semaphore);
    
    return(ret);
}

void ctrlm_irdb_t::normalize_string(std::string &str) {
    std::transform(str.begin(), str.end(), str.begin(), [](unsigned char c) {
        switch (c) {
            case u'à': case u'á': case u'ä': case u'â': case u'ã': case u'å':
            case u'À': case u'Á': case u'Ä': case u'Â': case u'Ã': case u'Å': {
                c = 'a';
                break;
            }
            case u'é': case u'è': case u'ê': case u'ë':
            case u'È': case u'É': case u'Ê': case u'Ë': {
                c = 'e';
                break;
            }
            case u'ì': case u'í': case u'î': case u'ï':
            case u'Ì': case u'Í': case u'Î': case u'Ï': {
                c = 'i';
                break;
            }
            case u'ò': case u'ó': case u'ô': case u'õ': case u'ö': case u'ø':
            case u'Ò': case u'Ó': case u'Ô': case u'Õ': case u'Ö': case u'Ø': {
                c = 'o';
                break;
            }
            case u'ù': case u'ú': case u'û': case u'ü':
            case u'Ù': case u'Ú': case u'Û': case u'Ü': {
                c = 'u';
                break;
            }
            case u'ß': {
                c = 'b';
                break;
            }
            case u'Ñ': case u'ñ': {
                c = 'n';
                break;
            }
            default: {
                c = std::tolower(c);
                break;
            }
		}
        return(c);
    });
}
