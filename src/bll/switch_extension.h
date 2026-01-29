/**
 * @file switch_extension.h
 * @author Chen Peng
 * @brief  Abstract switch class providing send code interface.
 * @version 0.1
 * @date 2023-06-05
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef BLL_SWITCH_EXTENSION_H__
#define BLL_SWITCH_EXTENSION_H__

#include "bll/common_enum.h"
#include <cstdint>

namespace bll {

    class SwitchExtension {
      public:
        SwitchExtension();
        virtual ~SwitchExtension();

      public:
        virtual bool send_antenna_code(uint32_t port_number, AntennaType antenna_type, const int32_t *code, uint32_t code_length) const = 0;
    };
}

#endif